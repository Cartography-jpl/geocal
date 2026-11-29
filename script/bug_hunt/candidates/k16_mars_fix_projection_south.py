"""Candidate K16: mars_fix_projection's HiRISE correction in the southern
hemisphere.

Run: py.sh python candidates/k16_mars_fix_projection_south.py

With hirise_correction, mars_fix_projection swaps latitude_of_origin and
standard_parallel_1 of an "Equirectangular MARS" projection. Its patterns
are ([\\d.]+) (misc.py:233, :234), which match no minus sign. Two small
GeoTIFFs with the projection as HiRISE labels it (standard_parallel_1 0 and
latitude_of_origin +40 or -40) go through the function; printed: the two
parameters of the result. The swap is expected in both.
"""

import re

import geocal
import numpy as np
from osgeo import gdal, osr

WKT = (
    'PROJCS["Equirectangular MARS",GEOGCS["GCS_MARS",DATUM["D_MARS",'
    'SPHEROID["MARS",3396190,0]],PRIMEM["Reference_Meridian",0],'
    'UNIT["degree",0.0174532925199433]],PROJECTION["Equirectangular"],'
    'PARAMETER["standard_parallel_1",0],PARAMETER["central_meridian",180],'
    'PARAMETER["false_easting",0],PARAMETER["false_northing",0],'
    'PARAMETER["latitude_of_origin",LAT],UNIT["metre",1]]'
)


def params(p):
    return {
        k: v
        for k, v in re.findall(
            r'PARAMETER\["(latitude_of_origin|standard_parallel_1)",([^\]]+)\]', p
        )
    }


for lat in (40, -40):
    fin, fout = f"k16_in_{lat}.tif", f"k16_out_{lat}.vrt"
    ds = gdal.GetDriverByName("GTiff").Create(fin, 4, 4, 1, gdal.GDT_Byte)
    srs = osr.SpatialReference()
    srs.ImportFromWkt(WKT.replace("LAT", str(lat)))
    ds.SetSpatialRef(srs)
    ds.SetGeoTransform((0.0, 1.0, 0.0, 0.0, 0.0, -1.0))
    ds.GetRasterBand(1).WriteArray(np.zeros((4, 4), dtype=np.uint8))
    ds = None
    before = gdal.Open(fin).GetProjectionRef()
    geocal.mars_fix_projection(fin, fout, 1, hirise_correction=True)
    after = gdal.Open(fout).GetProjectionRef()
    print(
        f"latitude_of_origin {lat:+d}: name matches: {bool(re.search('Equirectangular[_ ]MARS', before))}"
    )
    print("   before:", params(before))
    print("   after: ", params(after), " swapped:", params(after) != params(before))
