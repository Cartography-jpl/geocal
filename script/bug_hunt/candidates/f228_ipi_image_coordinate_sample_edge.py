"""Candidate F228: Ipi.image_coordinate (not extended) refuses the first
half of the first sample and accepts the half sample past the last one,
while it takes both half lines at the ends.

Run: py.sh python candidates/f228_ipi_image_coordinate_sample_edge.py

ipi.cc:199 refuses fres.sample < 0 and fres.sample >= number_sample, the
range of pixel *corners* shifted by half a pixel: pixel 0 covers -0.5 to
0.5, the last pixel n-1 covers n-1.5 to n-0.5. Sample 0.0 itself fails too
(the root comes back a hair below 0). Lines are checked by time against
the time table, which takes -0.5 to max_line + 0.5. Nothing in the library
calls this form (IpiImageGroundConnection uses the extended one), so only
python users of Ipi.image_coordinate see it.
"""

import geocal

t = geocal.Time.parse_time("2015-02-03T10:00:00Z")
cam = geocal.QuaternionCamera(
    geocal.Quaternion_double(1, 0, 0, 0),
    1,
    100,
    2e-3,
    2e-3,
    700.0,
    geocal.FrameCoordinate(0, 50),
)
tt = geocal.ConstantSpacingTimeTable(t, t + 1.0, 3e-4)
ipi = geocal.Ipi(geocal.KeplerOrbit(), cam, 0, tt.min_time, tt.max_time, tt)
igc = geocal.IpiImageGroundConnection(ipi, geocal.SimpleDem(), None)
print("sample  inside the image?  Ipi.image_coordinate success")
for s in (-0.6, -0.4, 0.0, 0.3, 98.7, 99.4, 99.6):
    gc = igc.ground_coordinate(geocal.ImageCoordinate(500, s))
    print(f"  {s:6.1f}  {-0.5 <= s < 99.5!s:5s}  {ipi.image_coordinate(gc)[1]}")
print("line (max_line", tt.max_line, ")")
for ln in (-0.4, 0.0, tt.max_line + 0.4):
    gc = igc.ground_coordinate(geocal.ImageCoordinate(ln, 50))
    print(f"  {ln:8.1f}  {ipi.image_coordinate(gc)[1]}")
