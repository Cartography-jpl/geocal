#!/usr/bin/env python
"""Generate the small synthetic Landsat 7 tile set used by the Landsat7Global
and Landsat7Panchromatic unit tests.

The real mosaic is made of 5 degree tiles, each 9475 x 9475 pixels (band 62,
VICAR files, directory band62_VICAR) or 37900 x 37900 pixels (band 8,
panchromatic GeoTIFF files). That is far too big to check in. The multifile
classes place a tile using the file name and the ULC of the file (from its map
info), so a file only needs to cover the part of the tile the tests use.
Tile names are the lower left corner of the tile, in whole degrees (so
n45w80 is 5 degrees north of n40w80).

  band 62 (VICAR, HALF), in band62_VICAR/:
     n45w80_band62: 4 samples wide, but the full 9476 lines.
     n40w80_band62, n40w75_band62: 9476 samples wide, but the top 4 lines.
  band 8 (GeoTIFF, Int32), in this directory:
     n40w80_band8.tif, n40w75_band8.tif: the full 37901 samples, top 4 lines
        (written with DEFLATE and a horizontal predictor so they are tiny).

The tiles are laid out like this (lat 45 is where n45w80's bottom edge meets
n40w80's top edge, lon -75 is where n40w80 meets n40w75):

    n45w80
    n40w80  n40w75

Pixel centers: for the map info the classes use (mi_ref.subset(0.5, 0.5, ...))
pixel (i, j) of a tile is centered at (tile_top_lat - (i + 1) / N,
tile_left_lon + (j + 1) / N), with N = pixels per degree (1895 for band 62,
7580 for band 8). The data is the exact linear function

   value(lat, lon) = 20000 + N * (lon + 80) + N * (lat - 50)

which is an integer at all pixel centers (a slope of 1 per pixel in each
direction), so bilinear interpolation reproduces it exactly.

Run from this directory, in an environment with geocal installed:
    python make_tiles.py
"""

import os

import numpy as np
from geocal import (
    GdalRasterImage,
    GeodeticConverter,
    ImageCoordinate,
    MapInfo,
    VicarRasterImage,
)

TILE_DEG = 5


def value(lat, lon, n):
    return np.rint(20000 + n * (lon + 80) + n * (lat - 50)).astype(np.int64)


def tile_map_info(lat, lon, n, nline, nsamp):
    num_pix = n * TILE_DEG
    mi = MapInfo(
        GeodeticConverter(), lon, lat + TILE_DEG, lon + TILE_DEG, lat, num_pix, num_pix
    )
    return mi.subset(0.5, 0.5, num_pix + 1, num_pix + 1).subset(0, 0, nsamp, nline)


def data(lat, lon, n, nline, nsamp):
    i = np.arange(nline)[:, None]
    j = np.arange(nsamp)[None, :]
    return value(lat + TILE_DEG - (i + 1) / n, lon + (j + 1) / n, n)


def write_vicar(fname, lat, lon, nline, nsamp):
    n = 1895
    mi = tile_map_info(lat, lon, n, nline, nsamp)
    f = VicarRasterImage(fname, mi, "HALF")
    f.write(0, 0, data(lat, lon, n, nline, nsamp).astype(np.int16))
    f.close()
    g = VicarRasterImage(fname)
    gc = g.ground_coordinate(ImageCoordinate(0, 0))
    assert abs(gc.latitude - (lat + TILE_DEG - 1 / n)) < 1e-9
    assert abs(gc.longitude - (lon + 1 / n)) < 1e-9


def write_gtiff(fname, lat, lon, nline, nsamp):
    n = 7580
    mi = tile_map_info(lat, lon, n, nline, nsamp)
    f = GdalRasterImage(
        fname,
        "GTIFF",
        mi,
        1,
        GdalRasterImage.Int32,
        "COMPRESS=DEFLATE PREDICTOR=2",
    )
    f.write(0, 0, data(lat, lon, n, nline, nsamp).astype(np.int32))
    f.close()
    g = GdalRasterImage(fname)
    gc = g.ground_coordinate(ImageCoordinate(0, 0))
    assert abs(gc.latitude - (lat + TILE_DEG - 1 / n)) < 1e-9
    assert abs(gc.longitude - (lon + 1 / n)) < 1e-9


if __name__ == "__main__":
    os.chdir(os.path.dirname(os.path.abspath(__file__)))
    nb = 1895 * TILE_DEG + 1
    write_vicar("band62_VICAR/n45w80_band62", 45, -80, nb, 4)
    write_vicar("band62_VICAR/n40w80_band62", 40, -80, 4, nb)
    write_vicar("band62_VICAR/n40w75_band62", 40, -75, 4, nb)
    nb = 7580 * TILE_DEG + 1
    write_gtiff("n40w80_band8.tif", 40, -80, 4, nb)
    write_gtiff("n40w75_band8.tif", 40, -75, 4, nb)
