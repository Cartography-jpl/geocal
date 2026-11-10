#!/usr/bin/env python
"""Generate the small synthetic SRTM tile directory used by the SrtmDem,
SrtmDemData and SrtmLwmData unit tests.

Real SRTM tiles are 3601 x 3601 pixels (26 MB each), far too big to check
in. The multifile classes position a tile using the ULC of the file (from
its map info label) and the file name, so a file only has to cover the part
of the tile that the tests look at. Each tile here is 3601 lines (the full
height, so tiles meet at lat boundaries) by only NSAMP samples (the left
columns of the tile). Four of the tiles cover 2x2 degrees:

   n35w119  n35w118
   n34w119  n34w118

(the name is the lower left corner of the tile, as for real SRTM tiles).
These are NSAMP samples wide, so they test crossing a latitude boundary
(at lat 35 and in the first NSAMP columns). A longitude boundary can't be
tested with narrow tiles, so there are also two "wide" tiles n36w119 and
n36w118 with the full 3601 samples but only WIDE_NLINE lines (the top of the
tile), which meet at lon -118.

The height field is an exact linear function of latitude and longitude
sampled at the pixel centers (area pixels, 1/3600 degree), so bilinear
interpolation reproduces it exactly:

   height(lat, lon) = 11000.5 + 7200 * (lon + 119) + 3600 * (lat - 37)

(a 2 m/pixel slope in longitude and 1 m/pixel in latitude; the values are
integers at the pixel centers). The land/water mask
value is 2*(tile_lat - 34) + (sample >= 2) + 4 * (tile_lon == -118), a code
that identifies the tile and the column.

Run from this directory, in an environment with geocal installed:
    python make_tiles.py
"""

import os

import numpy as np
from geocal import Geodetic, GeodeticConverter, MapInfo, VicarRasterImage

NSAMP = 4
NLINE = 3601
WIDE_NLINE = 6
PER_DEG = 3600


def height(lat, lon):
    return 11000.5 + 7200 * (lon + 119) + 3600 * (lat - 37)


def write_tile(fname, lat, lon, kind, nline=NLINE, nsamp=NSAMP):
    # ULC of the tile (the name is the lower left corner), area pixel
    mi = MapInfo(
        GeodeticConverter(),
        lon,
        lat + 1,
        lon + 1,
        lat,
        PER_DEG,
        PER_DEG,
    )
    mi = mi.subset(0, 0, nsamp, nline)
    r = np.arange(nline)
    c = np.arange(nsamp)
    la = (lat + 1) - (r[:, None] + 0.5) / PER_DEG
    lo = lon + (c[None, :] + 0.5) / PER_DEG
    if kind == "dem":
        d = np.rint(height(la, lo)).astype(np.int16)
        typ = "HALF"
    else:
        d = (2 * (lat - 34) + (c[None, :] >= 2) + 4 * (lon == -118)) * np.ones(
            (nline, 1)
        )
        d = d.astype(np.uint8)
        typ = "BYTE"
    f = VicarRasterImage(fname, mi, typ)
    f.write(0, 0, d)
    f.close()


if __name__ == "__main__":
    os.chdir(os.path.dirname(os.path.abspath(__file__)))
    for lat in (34, 35):
        for lon in (-119, -118):
            name = f"n{lat}w{-lon}"
            write_tile(f"{name}_L2.hlf", lat, lon, "dem")
            write_tile(f"{name}_lwm_L2.img", lat, lon, "lwm")
    for lon in (-119, -118):
        write_tile(f"n36w{-lon}_L2.hlf", 36, lon, "dem", WIDE_NLINE, NLINE)
