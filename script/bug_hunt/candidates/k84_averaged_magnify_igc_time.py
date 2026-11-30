"""Candidate K84: AveragedImageGroundConnection and
MagnifyBilinearImageGroundConnection don't pass on has_time and
pixel_time.

Run: py.sh python candidates/k84_averaged_magnify_igc_time.py

Neither class (raster_averaged.h, magnify_bilinear.h) overrides has_time
or pixel_time, so over a time based connection they get the base
defaults: has_time False, pixel_time "not implemented". Only
ImageGroundConnectionCopy forwards them (image_ground_connection.h:818).
Sibling of finding 144 (fix plan 2, section 2.3 item 6). A forward would
need the line scaled to the raw image.

Shown: an IpiImageGroundConnection (KeplerOrbit, a push broom
QuaternionCamera, 0.01 s a line) with a 100 x 100 image, averaged 2 x 2
and magnified 2 times. Right answer: has_time True; pixel_time of the
averaged pixel (10, 5) is the raw time at line 2 * 10 + 0.5 (the centre of
raw lines 20 and 21), of the magnified pixel (10, 5) the raw time at line
(10 - 0.5) / 2 (for the convention of magnify_bilinear, roughly 4.75 to
5): either way about 0.205 s and 0.05 s after the start.
"""

import geocal
import numpy as np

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
tt = geocal.ConstantSpacingTimeTable(t, t + 1.0, 0.01)
ipi = geocal.Ipi(geocal.KeplerOrbit(), cam, 0, tt.min_time, tt.max_time, tt)
img = geocal.MemoryRasterImage(100, 100)
img.write(0, 0, np.ones((100, 100), dtype=np.int32))
igc = geocal.IpiImageGroundConnection(ipi, geocal.SimpleDem(), img)
avg = geocal.AveragedImageGroundConnection(igc, 2, 2)
mag = geocal.MagnifyBilinearImageGroundConnection(igc, 2)
ic = geocal.ImageCoordinate(10, 5)
for name, g in (("original", igc), ("averaged 2 x 2", avg), ("magnified 2", mag)):
    try:
        pt = f"{g.pixel_time(ic) - t:.3f} s"
    except RuntimeError as e:
        pt = f"raises {str(e).splitlines()[0][:50]!r}"
    print(f"{name:15s} has_time {g.has_time!s:5s}  pixel_time(10, 5) - t0: {pt}")
print("Right answer: has_time True for all; about 0.100, 0.205, 0.05 s")
