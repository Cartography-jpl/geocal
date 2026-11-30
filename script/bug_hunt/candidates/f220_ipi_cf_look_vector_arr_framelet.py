"""Candidate F220: IpiImageGroundConnection.cf_look_vector_arr takes the
frame line from the loop index, not from the image line, for a camera with
more than one line (a framelet or frame camera).

Run: py.sh python candidates/f220_ipi_cf_look_vector_arr_framelet.py

ipi_image_ground_connection.cc:108 gets the time of image line
i + ln_start from the time table but ignores the frame coordinate it
returns, and :119 picks the look vector of frame line i % nline_framelet.
The frame line of image line L is L % nline_framelet (the time table says
so), so any ln_start that isn't a multiple of the framelet size, and every
image line of a call with nline smaller than the framelet, gets the wrong
camera line. IgcRayCaster refuses such a start (igc_ray_caster.cc:101), but
its default Number_line_framelet is 1 (igc_ray_caster.h:92), and then every
call is cf_look_vector_arr(k, ..., 1, ...): frame line 0 for every line.

Oracle: the base class version (ImageGroundConnectionCopy doesn't override
cf_look_vector_arr), which calls cf_look_vector per pixel, and the time
table's own frame line. One pixel is 2e-3 / 700 rad = 0.589 arcsec here.
"""

import geocal
import numpy as np

t = geocal.Time.parse_time("2015-02-03T10:00:00Z")
cam = geocal.QuaternionCamera(
    geocal.Quaternion_double(1, 0, 0, 0),
    4,
    50,
    2e-3,
    2e-3,
    700.0,
    geocal.FrameCoordinate(1.5, 25),
)
tt = geocal.ConstantSpacingFrameletTimeTable(t, t + 1.0, 4, 1e-2)
ipi = geocal.Ipi(geocal.KeplerOrbit(), cam, 0, tt.min_time, tt.max_time, tt)
igc = geocal.IpiImageGroundConnection(ipi, geocal.SimpleDem(), None)
pix = 2e-3 / 700.0


def angle_pixel(a, b):
    a = a / np.linalg.norm(a)
    b = b / np.linalg.norm(b)
    return np.arccos(min(1.0, float(np.dot(a, b)))) / pix


ln_start = 1
a = igc.cf_look_vector_arr(ln_start, 0, 4, 1)
b = geocal.ImageGroundConnectionCopy(igc).cf_look_vector_arr(ln_start, 0, 4, 1)
print("image line, frame line (time table), Ipi version vs per pixel (pixels)")
for i in range(4):
    _, fc = tt.time(geocal.ImageCoordinate(ln_start + i, 0))
    print(
        f"  {ln_start + i}  {fc.line:.0f}  "
        f"{angle_pixel(a[i, 0, 0, 0, 0, 1, :], b[i, 0, 0, 0, 0, 1, :]):.3f}"
    )
print("one line at a time (nline=1), as IgcRayCaster with framelet 1 asks:")
for ln in range(4):
    a1 = igc.cf_look_vector_arr(ln, 0, 1, 1)
    b1 = geocal.ImageGroundConnectionCopy(igc).cf_look_vector_arr(ln, 0, 1, 1)
    print(
        f"  line {ln}: {angle_pixel(a1[0, 0, 0, 0, 0, 1, :], b1[0, 0, 0, 0, 0, 1, :]):.3f}"
    )
print("Right answer: 0 pixels everywhere")
