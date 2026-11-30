"""Candidate K64: GdalDem scales heights by the horizontal linear unit.

Run: py.sh python candidates/k64_gdal_dem_linear_unit.py

GdalDem passes t->linear_unit_scale() (gdal_dem.h:92) as DemTiledFile's
Scale, "Value to multiple underlying data by to get meters"
(dem_tiled_file.h:30). linear_unit_scale is OGRSpatialReference::
GetLinearUnits (geocal_gdal.cc:176), the unit of the map's x and y. The
class comment (gdal_dem.h:11) says the values "should give the height in
meters above sea level". A file in a projection measured in feet whose
heights are metres (GDAL's band unit type says "m") is scaled by 0.3048.

Shown: the same Float32 file holding 100.0, with the band unit "m", in
UTM (metres), geographic (degrees) and California zone 5 in US feet
(EPSG:2229). SimpleDatum(0), so the height above the ellipsoid is the
value times the scale. Contract (class comment, and the band's own unit):
100.0 each time.
"""

import os
import tempfile

import geocal
import numpy as np
from osgeo import gdal, osr

gdal.UseExceptions()

cases = (
    ("UTM 11N (metre)", 32611, (400000.0, 30.0, 0, 3800000.0, 0, -30.0)),
    ("WGS 84 geographic", 4326, (-118.0, 0.001, 0, 34.0, 0, -0.001)),
    ("CA zone 5 (US foot)", 2229, (6400000.0, 100.0, 0, 1900000.0, 0, -100.0)),
)
with tempfile.TemporaryDirectory() as d:
    for name, epsg, gt in cases:
        fn = os.path.join(d, f"dem_{epsg}.tif")
        ds = gdal.GetDriverByName("GTiff").Create(fn, 10, 10, 1, gdal.GDT_Float32)
        srs = osr.SpatialReference()
        srs.ImportFromEPSG(epsg)
        ds.SetProjection(srs.ExportToWkt())
        ds.SetGeoTransform(gt)
        b = ds.GetRasterBand(1)
        b.WriteArray(np.full((10, 10), 100.0, dtype=np.float32))
        b.SetUnitType("m")
        ds = None
        dem = geocal.GdalDem(fn, geocal.SimpleDatum(0))
        ds = gdal.Open(fn)
        unit = ds.GetRasterBand(1).GetUnitType()
        ds = None
        print(
            f"{name:22s} band unit {unit!r}: elevation(5, 5) = "
            f"{dem.elevation(5, 5):9.4f}  (file value 100.0)"
        )
print("Contract: 100.0 in every row (heights in metres, gdal_dem.h:11)")
