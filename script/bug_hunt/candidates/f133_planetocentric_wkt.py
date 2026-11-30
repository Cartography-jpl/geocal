"""F133: a planetocentric MapInfo written to a GDAL file is lost, because of
one wrong argument.

Run: py.sh python candidates/f133_planetocentric_wkt.py

gdal_map_info (geocal_gdal.cc:292) calls OGRSpatialReference::SetGeogCS with
PlanetConstant::flattening, where GDAL's argument is the inverse flattening
(a / (a - b)). PROJ refuses 0.0059 as an inverse flattening ("Invalid
ellipsoid parameters"), the coordinate system stays empty, no error reaches
the caller, and the file has no projection: read back, it has no MapInfo.
(geocal_gdal_test.cc:206 expects the empty projection, as a "known
limitation".) Printed: what the file has after geocal wrote it, and the same
call made here with the inverse flattening, which geocal reads back as a
PlanetocentricConverter.
"""

import geocal
from osgeo import gdal, osr

MARS = 499
a = geocal.PlanetConstant.a(MARS)
b = geocal.PlanetConstant.b(MARS)
print(f"PlanetConstant: a {a:.1f} m, b {b:.1f} m, flattening {(a - b) / a:.8f},")
print(f"                inverse flattening {a / (a - b):.4f}")
mi = geocal.MapInfo(
    geocal.PlanetocentricConverter(MARS), 10.0, 20.0, 10.1, 19.9, 100, 100
)
f = geocal.GdalRasterImage("f133.tif", "GTiff", mi, 1, geocal.GdalRasterImage.Byte)
print("written by geocal, no error. has_map_info of the object:", f.has_map_info)
f.close()
ds = gdal.Open("f133.tif")
print(f"projection in the file: {ds.GetProjection()!r}")
back = geocal.GdalRasterImage("f133.tif")
print("read back by geocal: has_map_info", back.has_map_info)
print("WRONG: the map projection is lost" if not back.has_map_info else "ok")

print("\nThe same SetGeogCS call from here:")
gdal.UseExceptions()
for label, v in (("flattening", (a - b) / a), ("inverse flattening", a / (a - b))):
    s = osr.SpatialReference()
    try:
        s.SetGeogCS("GCS_MARS", "D_MARS", "MARS", a, v, "Reference_Meridian")
    except RuntimeError as e:
        print(f"  with the {label} ({v:.6f}): {e}")
        continue
    d = gdal.GetDriverByName("GTiff").Create("f133b.tif", 100, 100, 1, gdal.GDT_Byte)
    d.SetProjection(s.ExportToWkt())
    d.SetGeoTransform(list(mi.transform))
    d = None
    back = geocal.GdalRasterImage("f133b.tif")
    print(
        f"  with the {label} ({v:.4f}): semi minor axis {s.GetSemiMinor():.1f};"
        f" geocal reads has_map_info {back.has_map_info},"
        f" {type(back.map_info.coordinate_converter).__name__}"
    )
