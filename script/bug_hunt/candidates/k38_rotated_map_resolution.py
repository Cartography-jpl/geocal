"""Candidate K38: MapInfo.rotated_map's resolution away from latitude 15.

Run: py.sh python candidates/k38_rotated_map_resolution.py

_rotated_map_gc (python/geocal/map_info_extension.py:13) rotates the map's
transform, covers a fixed box (latitude and longitude 10 to 20), and
scales by self.resolution_meter / mi.resolution_meter there. Its docstring
(and rotated_map's, :49) says the map resolution is preserved. For a
geodetic map the size of a pixel in meters depends on the latitude, so
scaling at latitude 15 is right only near latitude 15.

Printed, for a geodetic map of 0.5 m (resolution_meter, the larger of the
two pixel sides) at latitudes 15 (control), 45, 60 and 75, and a ground
track turned 13 degrees from north: the resolution_meter of the rotated
map after covering the track (what rotated_map returns), against 0.5.
"""

import math

import geocal
from geocal.map_info_extension import _rotated_map_gc

for lat in (15.0, 45.0, 60.0, 75.0):
    lon = 10.0
    d = 1e-4
    mi = geocal.MapInfo(geocal.GeodeticConverter(), lon, lat + d, lon + d, lat, 10, 10)
    mi = mi.scale(0.5 / mi.resolution_meter, 0.5 / mi.resolution_meter)
    # a 2 km ground track 13 degrees from north
    dlat = 2000.0 / 111000.0
    gc1 = geocal.Geodetic(lat, lon)
    gc2 = geocal.Geodetic(
        lat + dlat * math.cos(math.radians(13)),
        lon + dlat * math.sin(math.radians(13)) / math.cos(math.radians(lat)),
    )
    rmi = _rotated_map_gc(mi, gc1, gc2)
    out = rmi.cover([gc1, gc2])
    print(
        f"latitude {lat:4.0f}: input resolution_meter {mi.resolution_meter:.4f};"
        f" rotated map over the track {out.resolution_meter:.4f}"
        f" (x {out.resolution_x:.4f}, y {out.resolution_y:.4f}); expected 0.5"
    )
