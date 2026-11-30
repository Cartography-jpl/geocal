"""Candidate K56: AveragedImageGroundConnection and
MagnifyBilinearImageGroundConnection don't pass on has_time and pixel_time.

Run: py.sh python candidates/k56_wrapper_igc_has_time.py

Fix plan 2 §2.3 item 6 (sibling of finding 144). ImageGroundConnection's
defaults are has_time False and pixel_time raising
(image_ground_connection.h:271, :278); ImageGroundConnectionCopy forwards
them (:818), the averaged and magnified connections (raster_averaged.h,
magnify_bilinear.h) don't. The contract: the time of the raw image line
the pixel comes from (line * 2 averaged, line / 2 magnified), as the inner
connection has one.

Printed: has_time and pixel_time of an IpiImageGroundConnection over a
pushbroom, and of the averaged (2 x 2) and magnified (x 2) connections over
it, at the pixel that covers raw line 100.
"""

import geocal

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
tt = geocal.ConstantSpacingTimeTable(t, t + 7.5e-5 * 256, 7.5e-5)
ipi = geocal.Ipi(geocal.KeplerOrbit(), cam, 0, tt.min_time, tt.max_time, tt)
igc = geocal.IpiImageGroundConnection(
    ipi, geocal.SimpleDem(), geocal.MemoryRasterImage(257, 256)
)
cases = (
    ("IpiImageGroundConnection", igc, geocal.ImageCoordinate(100, 50)),
    (
        "AveragedImageGroundConnection(2, 2)",
        geocal.AveragedImageGroundConnection(igc, 2, 2),
        geocal.ImageCoordinate(49.75, 24.75),
    ),
    (
        "MagnifyBilinearImageGroundConnection(2)",
        geocal.MagnifyBilinearImageGroundConnection(igc, 2),
        geocal.ImageCoordinate(200.5, 100.5),
    ),
)
for name, g, ic in cases:
    try:
        pt = f"{g.pixel_time(ic) - t:.6f} s after the first line"
    except Exception as e:  # noqa: BLE001
        pt = f"{type(e).__name__}: {e}"
    print(f"{name}: has_time {g.has_time}; pixel_time {pt}")
print(f"expected for all three: has_time True, pixel_time {100 * 7.5e-5:.6f} s")
