"""Candidate F165: is a pixel of a multifile DEM where its tile file says?

Run: py.sh python candidates/f165_multifile_tile_registration.py

UsgsDemData, Srtm90mData and SrtmDemData take the map of the whole mosaic
from a reference map written into the code (mi_ref: usgs_dem.cc:74,
srtm_90m_dem.cc:78, srtm_dem.cc:67) and place each file by rounding its upper
left pixel to that grid (cart_lab_multifile.cc:517, :536). If the reference
map is half a pixel off the files, every height is read half a pixel away
from where the file has it.

For pixels of each tile in unit_test_data, read through GDAL (or the VICAR
reader) alone: the tile's own ground coordinate of the pixel centre and its
value. The multifile's value at the pixel it gives for that ground
coordinate must be the same, and the pixel coordinate must be a whole
number (the centre of a pixel of the mosaic).
"""

import glob
import os

import geocal

data = os.path.join(os.environ["BH_REPO"], "unit_test_data")


def check(name, mf, tile, pixels):
    worst = 0.0
    nbad = 0
    for ln, smp in pixels:
        g = tile.ground_coordinate(geocal.ImageCoordinate(ln, smp))
        ic = mf.coordinate(g)
        worst = max(
            worst, abs(ic.line - round(ic.line)), abs(ic.sample - round(ic.sample))
        )
        v = mf.read(round(ic.line), round(ic.sample))
        if v != tile.read(ln, smp):
            nbad += 1
    print(
        f"  {name}: largest distance of a tile pixel centre from a mosaic pixel "
        f"centre {worst:.4f} pixel; {nbad} of {len(pixels)} values differ"
    )


def pixels_of(tile):
    nl, ns = tile.number_line, tile.number_sample
    ls = sorted({0, 1, nl // 3, nl // 2, nl - 2, nl - 1})
    ss = sorted({0, 1, ns // 3, ns // 2, ns - 2, ns - 1})
    return [(a, b) for a in ls for b in ss]


print("UsgsDemData (unit_test_data/usgs_dem)")
mf = geocal.UsgsDemData(os.path.join(data, "usgs_dem"))
for f in sorted(glob.glob(os.path.join(data, "usgs_dem", "*.tif"))):
    t = geocal.GdalRasterImage(f)
    check(os.path.basename(f), mf, t, pixels_of(t))

print("Srtm90mData (unit_test_data/srtm_90m_dem)")
mf = geocal.Srtm90mData(os.path.join(data, "srtm_90m_dem"))
for f in sorted(glob.glob(os.path.join(data, "srtm_90m_dem", "*.tif"))):
    t = geocal.GdalRasterImage(f)
    check(os.path.basename(f), mf, t, pixels_of(t))

print(
    "SrtmDemData (unit_test_data/srtm_synthetic; the files say pixel is "
    "area, and force_area_pixel is the default)"
)
mf = geocal.SrtmDemData(os.path.join(data, "srtm_synthetic"))
for f in sorted(glob.glob(os.path.join(data, "srtm_synthetic", "*_L2.hlf"))):
    t = geocal.VicarLiteRasterImage(f)
    check(os.path.basename(f), mf, t, pixels_of(t))
