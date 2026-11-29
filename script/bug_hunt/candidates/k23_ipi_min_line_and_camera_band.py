"""Candidate K23: Ipi with a time table whose min_line is not 0, and the
second band in QuaternionCamera::parameter_with_derivative.

Run: py.sh python candidates/k23_ipi_min_line_and_camera_band.py

(a) Ipi::image_coordinate_extended extrapolates lines outside the time table
(ipi.cc:96 on). Table A has lines 0 to 255; table B is a MeasuredTimeTable
of the same times for lines 50 to 150 only (min_line 50). Ground points are
made with A at known lines; B must give the same line, inside the table and
extrapolated on both sides. Run with two line spacings: a Time near 2015
has a resolution of about 1.2e-7 s, and the extrapolation takes its line
spacing from one pair of lines.
(b) Which cameras could reach band 1 of QuaternionCamera's parameter code:
the number of bands of each QuaternionCamera class that can be built here.
"""

import os

import geocal
import numpy as np

t = geocal.Time.parse_time("2015-02-03T10:00:00Z")
cam = geocal.QuaternionCamera(
    geocal.Quaternion_double(1, 0, 0, 0),
    1,
    256,
    2e-3,
    2e-3,
    2.85e3,
    geocal.FrameCoordinate(0, 128),
)


def run(DT):
    orb = geocal.KeplerOrbit(t - 10, t + 10)
    tta = geocal.ConstantSpacingTimeTable(t, t + DT * 255, DT)
    ttb = geocal.MeasuredTimeTable(
        geocal.Vector_Time([t + DT * i for i in range(50, 151)]), 50
    )
    print(
        f"line spacing {DT} s; table B: min_line {ttb.min_line} max_line {ttb.max_line}"
    )
    ipia = geocal.Ipi(orb, cam, 0, tta.min_time, tta.max_time, tta)
    ipib = geocal.Ipi(orb, cam, 0, tta.min_time, tta.max_time, ttb)
    igca = geocal.IpiImageGroundConnection(
        ipia, geocal.SimpleDem(), geocal.MemoryRasterImage(256, 256)
    )
    igcb = geocal.IpiImageGroundConnection(
        ipib, geocal.SimpleDem(), geocal.MemoryRasterImage(256, 256)
    )
    print(
        "(a) true line  sample | B image_coordinate_extended | error in line | with derivative"
    )
    worst = 0.0
    for ln, smp in (
        (2.0, 30.0),
        (20.0, 100.0),
        (48.5, 10.0),
        (49.5, 10.0),
        (50.0, 200.0),
        (100.25, 128.0),
        (150.0, 5.0),
        (150.6, 5.0),
        (151.5, 77.0),
        (200.0, 250.0),
        (254.0, 128.0),
    ):
        gc = igca.ground_coordinate(geocal.ImageCoordinate(ln, smp))
        ic, ok = igcb.image_coordinate_extended(gc)
        icd, okd = ipib.image_coordinate_with_derivative_extended(gc)
        if ok and okd:
            worst = max(worst, abs(ic.line - ln), abs(icd.line.value - ln))
            print(
                f"   {ln:7.2f} {smp:7.2f} | {ic.line:9.4f} {ic.sample:9.4f}        | {ic.line - ln:+.4f}"
                f"       | {icd.line.value - ln:+.4f}"
            )
        else:
            print(f"   {ln:7.2f} {smp:7.2f} | no solution")
    print(
        f"   largest line error {worst:.4f} (a time has 1e-7 s resolution: {1e-7 / DT:.4f} line)"
    )


run(7.5e-5)
run(1e-3)

print("(b) bands of the QuaternionCamera classes")
q = geocal.Quaternion_double(1, 0, 0, 0)
cams = {
    "QuaternionCamera": cam,
    "CameraRadialDistortion": geocal.CameraRadialDistortion(
        q,
        np.array([0, 1e-4, 0]),
        16,
        16,
        0.01,
        0.01,
        100.0,
        geocal.FrameCoordinate(8, 8),
    ),
    "QuickBirdCamera": geocal.QuickBirdCamera(),
    "MspiCamera": geocal.MspiCamera(
        os.environ["BH_REPO"] + "/unit_test_data/mspi_camera_test.config"
    ),
}
for name, c in cams.items():
    print(
        f"   {name:24s} number_band {c.number_band}  parameter size {len(c.parameter)}"
        f"  (QuaternionCamera's would be {6 + 2 * c.number_band})"
    )
