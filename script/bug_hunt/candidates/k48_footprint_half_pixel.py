"""Candidate K48: footprint_geometry of a RasterImage and of an
ImageGroundConnection.

Run: py.sh python candidates/k48_footprint_half_pixel.py

Both _footprint_geometry (python/geocal/raster_image_extension.py:110 and
python/geocal/image_ground_connection.py:234) project image coordinates
(0, 0), (nl, 0), (nl, ns), (0, ns): the centre of the first pixel and the
point half a pixel beyond the outer edge of the last one. The docstrings
say "the 4 corners of the image". The image's corners are -0.5 and
n - 0.5. The connection's version also reads self.image.number_line, not
self.number_line, so a connection with no image fails.

Printed: the footprint's x (longitude) and y (latitude) range for a
10 x 10 image on a 0.1 degree geodetic map from longitude 10 to 11 and
latitude 19 to 20 (the corners are exactly those), as a RasterImage and as
a MapInfoImageGroundConnection; then footprint_geometry of a connection
built with no image.
"""

import geocal

mi = geocal.MapInfo(geocal.GeodeticConverter(), 10, 20, 11, 19, 10, 10)
img = geocal.MemoryRasterImage(mi)


def rng(g):
    env = g.GetEnvelope()  # (minx, maxx, miny, maxy)
    return f"x {env[0]:.3f} to {env[1]:.3f}, y {env[2]:.3f} to {env[3]:.3f}"


print("RasterImage footprint:                ", rng(img.footprint_geometry()))
igc = geocal.MapInfoImageGroundConnection(img, geocal.SimpleDem())
print("MapInfoImageGroundConnection footprint:", rng(igc.footprint_geometry()))
print("the map's corners:                     x 10.000 to 11.000, y 19.000 to 20.000")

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
try:
    igc2 = geocal.IpiImageGroundConnection(ipi, geocal.SimpleDem(), None)
    print(f"IpiImageGroundConnection with no image: number_line {igc2.number_line}")
    g = igc2.footprint_geometry()
    print("  footprint_geometry:", rng(g))
except Exception as e:  # noqa: BLE001
    print(f"  footprint_geometry: {type(e).__name__}: {e}")
