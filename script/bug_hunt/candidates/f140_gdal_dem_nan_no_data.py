"""F140: GdalDem and a no data value that isn't an exact match.

Run: py.sh python candidates/f140_gdal_dem_nan_no_data.py

DemTiledFile::elevation (dem_tiled_file.cc:30) recognizes no data by
`t == no_data_value_`, the value from GDALRasterBand::GetNoDataValue
(geocal_gdal.h:299). NaN, the usual no data value of a Float32 DEM, never
compares equal, so a no data pixel is not treated as no data: no error with
Outside_dem_is_error true, and NaN in place of the 0 m the class documents
(and NaN for every point interpolated from that pixel). Printed: elevation at
a no data pixel, and height_reference_surface a quarter pixel away, for an
integer no data value, NaN and -9999.9 (a decimal value in a Float32 file,
which also could have missed: GDAL gives it back rounded to float, so it
works), with Outside_dem_is_error False and True.
"""

import geocal
import numpy as np


def make(name, dtype, nodata):
    mi = geocal.MapInfo(geocal.GeodeticConverter(), 10.0, 20.0, 10.01, 19.99, 10, 10)
    f = geocal.GdalRasterImage(name, "GTiff", mi, 1, dtype)
    a = np.full((10, 10), 100.0)
    a[5, 5] = nodata
    f.write(0, 0, a)
    f.close()
    from osgeo import gdal

    ds = gdal.Open(name, gdal.GA_Update)
    ds.GetRasterBand(1).SetNoDataValue(nodata)
    ds = None
    return mi


for label, dtype, nodata in (
    ("Int16, no data -9999", geocal.GdalRasterImage.Int16, -9999.0),
    ("Float32, no data NaN", geocal.GdalRasterImage.Float32, float("nan")),
    ("Float32, no data -9999.9", geocal.GdalRasterImage.Float32, -9999.9),
):
    name = "f140_" + label.split(",")[0] + str(abs(hash(label)) % 1000) + ".tif"
    mi = make(name, dtype, nodata)
    for err in (False, True):
        d = geocal.GdalDem(name, geocal.SimpleDatum(0), 1, err)
        try:
            e = d.elevation(5, 5)
        except RuntimeError as ex:
            e = "raises: " + str(ex).split("\n")[0][:50]
        gc = mi.ground_coordinate(5.25, 5.25)
        try:
            h = f"{d.height_reference_surface(gc):.3f}"
        except RuntimeError as ex:
            h = "raises: " + str(ex).split("\n")[0][:50]
        print(
            f"{label:26s} Outside_dem_is_error {err!s:5s}: elevation(5, 5) {e}; "
            f"height near it {h}"
        )
print(
    "\nDocumented: no data gives 0 m (Outside_dem_is_error False) or an error"
    " (True). -9999 and -9999.9 do; NaN doesn't."
)
