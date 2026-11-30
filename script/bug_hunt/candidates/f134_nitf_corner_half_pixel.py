"""F134: the NITF corners set_rpc writes against the ones
map_info_from_nitf_corner reads.

Run: py.sh python candidates/f134_nitf_corner_half_pixel.py

gdal_rpc (geocal_gdal.cc:905) writes NITF_CORNERLAT1.. at image coordinates
-0.5 and size - 0.5, the outer corners of the corner pixels.
map_info_from_nitf_corner (gdal_raster_image.cc:496) takes the same four
numbers as the positions of GDAL pixel 0.5 and size - 0.5, which are the
centres of the corner pixels (image coordinate 0 and size - 1). One of the two
is half a pixel off at every corner. The RPC here is exactly linear (line from
latitude, sample from longitude, 0.001 degree a pixel), so the right MapInfo
is known. Printed: where the MapInfo made from the corners puts pixel
centres, and where the RPC does.
"""

import geocal

NL, NS = 20, 30
rpc = geocal.Rpc()
rpc.rpc_type = geocal.Rpc.RPC_B
rpc.line_offset, rpc.line_scale = 10, 10
rpc.sample_offset, rpc.sample_scale = 15, 15
rpc.latitude_offset, rpc.latitude_scale = 20.0, 0.01
rpc.longitude_offset, rpc.longitude_scale = 10.0, 0.015
rpc.height_offset, rpc.height_scale = 0, 100
den = [0.0] * 20
den[0] = 1.0
ln_num = [0.0] * 20
ln_num[2] = -1.0
sm_num = [0.0] * 20
sm_num[1] = 1.0
rpc.line_numerator, rpc.line_denominator = ln_num, den
rpc.sample_numerator, rpc.sample_denominator = sm_num, den

f = geocal.GdalRasterImage("", "MEM", NL, NS, 1, geocal.GdalRasterImage.Byte)
f.set_rpc(rpc)
for i in (1, 3):
    print(
        f"NITF_CORNERLAT{i} {float(f.metadata('NITF_CORNERLAT' + str(i))):.5f}"
        f" NITF_CORNERLON{i} {float(f.metadata('NITF_CORNERLON' + str(i))):.5f}"
    )
d = geocal.SimpleDem(0)
g = rpc.ground_coordinate(geocal.ImageCoordinate(0, 0), d)
print(f"RPC: centre of pixel (0, 0) lat {g.latitude:.5f} lon {g.longitude:.5f}")
mi = f.map_info_from_nitf_corner()
print(
    "line sample   RPC lat      lon       corner MapInfo lat  lon     difference (pixels)"
)
worst = 0.0
for ln, sm in (
    (0, 0),
    (0, NS - 1),
    (NL - 1, 0),
    (NL - 1, NS - 1),
    (NL / 2 - 0.5, NS / 2 - 0.5),
):
    g = rpc.ground_coordinate(geocal.ImageCoordinate(ln, sm), d)
    m = mi.ground_coordinate(sm, ln)
    dl = (m.latitude - g.latitude) / -0.001
    ds = (m.longitude - g.longitude) / 0.001
    worst = max(worst, abs(dl), abs(ds))
    print(
        f"{ln:5.1f} {sm:5.1f}   {g.latitude:.5f} {g.longitude:.5f}   "
        f"{m.latitude:.5f} {m.longitude:.5f}   {dl:+.3f} {ds:+.3f}"
    )
print(
    "pixel size of the corner MapInfo:",
    mi.transform[1],
    mi.transform[5],
    "(RPC: 0.001, -0.001)",
)
print("WRONG" if worst > 0.01 else "ok", f"largest difference {worst:.3f} pixel")
