"""Candidate F171: MspiCamera(file, extra_config) takes the paraxial
transform from the first file only.

Run: py.sh python candidates/f171_mspi_camera_extra_config.py

MspiCamera::read_config_file (mspi_camera.cc) reads File_name, adds
Extra_config_file over it, and takes every value from the merged
configuration (Y0 for the principal points among them), except the
paraxial transform: `paraxial_transform_ =
std::make_shared<MspiParaxialTransform>(File_name);` reads File_name
alone. MspiParaxialTransform has its own Y0 (y0_, the principal point it
subtracts in real_to_paraxial) and the a, b, c, d coefficients. So an
extra configuration that changes Y0 (or the coefficients) gives a camera
whose two Y0 disagree. AirMspiIgc and AirMspiIgcCollection pass
extra_initial_camera_model as Extra_config_file.

Shown: a camera from mspi_camera_test.config with an extra file setting
Y0 to the values of mspi_camera_test.config2, against a camera from one
file that is mspi_camera_test.config with that Y0 written in. Right answer:
the two cameras are the same (the same paraxial y0, the same look vector
for a frame coordinate).
"""

import os
import re
import tempfile

import geocal
import numpy as np

data = os.path.join(os.environ["BH_REPO"], "unit_test_data")
main = os.path.join(data, "mspi_camera_test.config")


def lines(fname):
    with open(fname) as fh:
        return fh.readlines()


def write(fname, txt):
    with open(fname, "w") as fh:
        fh.write(txt)


is_y0 = re.compile(r":\s*Y0\b")
y0_line = next(
    ln
    for ln in lines(os.path.join(data, "mspi_camera_test.config2"))
    if is_y0.search(ln)
)
with tempfile.TemporaryDirectory() as d:
    extra = os.path.join(d, "extra.config")
    write(extra, y0_line)
    merged = os.path.join(d, "merged.config")
    write(merged, "".join(y0_line if is_y0.search(ln) else ln for ln in lines(main)))
    cam_extra = geocal.MspiCamera(main, extra)
    cam_one = geocal.MspiCamera(merged)
    print(f"Y0 set by the extra file: {y0_line.split(':')[0].split()}")
    print(f"paraxial y0, main + extra: {list(cam_extra.paraxial_transform.y0)}")
    print(f"paraxial y0, one file    : {list(cam_one.paraxial_transform.y0)}")
    for band in (0, 6):
        fc = geocal.FrameCoordinate(0, 700)
        a = np.array(cam_extra.sc_look_vector(fc, band).direction)
        b = np.array(cam_one.sc_look_vector(fc, band).direction)
        ang = np.degrees(np.arccos(min(1.0, float(np.dot(a, b)))))
        f2 = cam_extra.frame_coordinate(cam_one.sc_look_vector(fc, band), band)
        print(
            f"band {band}: angle between the two cameras' look vectors for "
            f"(0, 700): {ang:.5f} deg; that look vector through the main + "
            f"extra camera is line {f2.line:.3f} (right: 0)"
        )
