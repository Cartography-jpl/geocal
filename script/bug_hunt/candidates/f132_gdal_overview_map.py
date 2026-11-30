"""F132: the MapInfo and RPC of GdalRasterImage.overview().

Run: py.sh python candidates/f132_gdal_overview_map.py

overview(n) returns the lower resolution image GDAL keeps in the file
(gdal_raster_image.cc:896). It is made from the dataset and the overview
band, and GdalBase::map_info() (geocal_gdal.cc:243) takes the size from the
band and the transform from the dataset, which is the full resolution one; the
RPC is the dataset's too. A 400 x 600 GeoTIFF with overviews 2 and 4 is made
here with GDAL itself. Printed: the ground location of the centre of the
overview's last pixel by its own MapInfo, and where that pixel really is (the
full resolution map, at the centre of the block of pixels it averages).
"""

import geocal
import numpy as np
from osgeo import gdal

NL, NS = 400, 600
mi = geocal.MapInfo(geocal.GeodeticConverter(), 10.0, 20.0, 10.6, 19.6, NS, NL)
f = geocal.GdalRasterImage("f132.tif", "GTiff", mi, 1, geocal.GdalRasterImage.Int16)
ln, sm = np.meshgrid(np.arange(NL), np.arange(NS), indexing="ij")
f.write(0, 0, (ln + sm).astype(np.int32))
rpc = geocal.Rpc()
rpc.rpc_type = geocal.Rpc.RPC_B
rpc.line_offset, rpc.line_scale = 200, 200
rpc.sample_offset, rpc.sample_scale = 300, 300
rpc.latitude_offset, rpc.latitude_scale = 19.8, 0.2
rpc.longitude_offset, rpc.longitude_scale = 10.3, 0.3
rpc.height_offset, rpc.height_scale = 0, 100
num = [0.0] * 20
den = [0.0] * 20
den[0] = 1.0
ln_num = list(num)
ln_num[2] = -1.0  # line from latitude
sm_num = list(num)
sm_num[1] = 1.0  # sample from longitude
rpc.line_numerator, rpc.line_denominator = ln_num, den
rpc.sample_numerator, rpc.sample_denominator = sm_num, den
f.set_rpc(rpc)
f.close()
ds = gdal.Open("f132.tif", gdal.GA_Update)
ds.BuildOverviews("AVERAGE", [2, 4])
ds = None

img = geocal.GdalRasterImage("f132.tif")
for n in (200, 100):
    ov = img.overview(n)
    fac = img.number_sample // ov.number_sample
    print(
        f"overview({n}): {ov.number_line} x {ov.number_sample} (factor {fac});"
        f" value at (10, 10) {ov.read(10, 10)}, full image at ({10 * fac}, {10 * fac})"
        f" {img.read(10 * fac, 10 * fac)}"
    )
    k, j = ov.number_line - 1, ov.number_sample - 1
    t = img.ground_coordinate(
        geocal.ImageCoordinate((k + 0.5) * fac - 0.5, (j + 0.5) * fac - 0.5)
    )
    if ov.has_map_info:
        g = ov.ground_coordinate(geocal.ImageCoordinate(k, j))
        bad = abs(g.latitude - t.latitude) > 1e-9
        print(
            f"  last pixel ({k}, {j}): its MapInfo says lat {g.latitude:.5f}"
            f" lon {g.longitude:.5f}; it is at lat {t.latitude:.5f} lon"
            f" {t.longitude:.5f}" + ("   WRONG" if bad else "")
        )
        print(
            "  pixel size of the overview's MapInfo:",
            ov.map_info.transform[1],
            "of the file:",
            mi.transform[1],
        )
    else:
        print("  no MapInfo")
    if ov.has_rpc:
        ic = ov.rpc.image_coordinate(t)
        bad = abs(ic.line - k) > 1e-3
        print(
            f"  its RPC puts that ground point at ({ic.line:.2f}, {ic.sample:.2f});"
            f" the pixel is ({k}, {j})" + ("   WRONG" if bad else "")
        )
    else:
        print("  no RPC")
