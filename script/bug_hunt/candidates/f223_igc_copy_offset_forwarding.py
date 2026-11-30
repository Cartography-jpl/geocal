"""Candidate F223: ImageGroundConnectionCopy and OffsetImageGroundConnection
don't pass on number_line and number_sample, and the offset one not
has_time and pixel_time either.

Run: py.sh python candidates/f223_igc_copy_offset_forwarding.py

The base class takes the size from the image (image_ground_connection.h:
239), and a connection made without one (an IpiImageGroundConnection with
image None, IgcRollingShutter, OrbitDataImageGroundConnection) overrides
number_line and number_sample. ImageGroundConnectionCopy forwards nearly
everything to the connection it wraps (:525 to :603) but not these, so a
copy of such a connection has 0 lines and 0 samples: cover(), resolution_
meter() (at line 0, sample 0 instead of the centre), IgcRayCaster(copy)
(npos 0). OffsetImageGroundConnection (:358) doesn't forward them either,
nor has_time and pixel_time, which the Copy does forward (:599).

Oracle: the wrapped connection.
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
tt = geocal.ConstantSpacingTimeTable(t, t + 1.0, 0.01)
ipi = geocal.Ipi(geocal.KeplerOrbit(), cam, 0, tt.min_time, tt.max_time, tt)
igc = geocal.IpiImageGroundConnection(ipi, geocal.SimpleDem(), None)
cp = geocal.ImageGroundConnectionCopy(igc)
off = geocal.OffsetImageGroundConnection(igc, 0.0, 0.0)
print("                 number_line number_sample has_time")
for name, g in (("original", igc), ("copy", cp), ("offset 0, 0", off)):
    print(f"  {name:14s} {g.number_line:6d} {g.number_sample:12d}   {g.has_time}")
for name, g in (("original", igc), ("copy", cp), ("offset 0, 0", off)):
    try:
        print(
            f"  {name} pixel_time(10, 5) - t0 = {g.pixel_time(geocal.ImageCoordinate(10, 5)) - t:.3f}"
        )
    except RuntimeError as e:
        print(f"  {name} pixel_time raises: {e}")
print(
    f"  resolution_meter(): original {igc.resolution_meter():.4f}, "
    f"copy {cp.resolution_meter():.4f}"
)
print("Right answer: the same as the original for every row")
