"""F141: GdalMultiBand.set_map_info and set_rpc don't reach its bands.

Run: py.sh python candidates/f141_gdal_multi_band_set_map_info.py

GdalMultiBand::set_map_info and set_rpc (gdal_multi_band.h:47, :46) write to
the GDAL dataset only. Each band is a GdalRasterImage that read its MapInfo
and RPC when it was made (none, for a new file) and keeps them
(RasterImageVariable map_info_, rpc_), so after the call the bands still say
has_map_info False, has_rpc False, and anything using the bands
(raster_image(i).map_info, coordinate, ground_coordinate, a copy to another
file through the bands) sees no map. GdalRasterImage.set_map_info on one band
of a file has the same problem for the other bands of the file. Printed:
has_map_info and has_rpc of the bands after the calls, and of the file opened
again.
"""

import geocal

mi = geocal.MapInfo(geocal.GeodeticConverter(), 10.0, 20.0, 10.01, 19.99, 10, 10)
rpc = geocal.Rpc()
rpc.rpc_type = geocal.Rpc.RPC_B
rpc.line_offset, rpc.line_scale = 5, 5
rpc.sample_offset, rpc.sample_scale = 5, 5
rpc.latitude_offset, rpc.latitude_scale = 19.995, 0.005
rpc.longitude_offset, rpc.longitude_scale = 10.005, 0.005
rpc.height_offset, rpc.height_scale = 0, 100
den = [1.0] + [0.0] * 19
rpc.line_numerator = [0.0, 0.0, -1.0] + [0.0] * 17
rpc.sample_numerator = [0.0, 1.0] + [0.0] * 18
rpc.line_denominator = den
rpc.sample_denominator = den

m = geocal.GdalMultiBand("f141.tif", "GTiff", 10, 10, 3, geocal.GdalRasterImage.Byte)
m.set_map_info(mi)
m.set_rpc(rpc)
for b in range(3):
    r = m.raster_image(b)
    print(
        f"GdalMultiBand after set_map_info, set_rpc: band {b} has_map_info"
        f" {r.has_map_info}, has_rpc {r.has_rpc}"
    )
m.close()
m2 = geocal.GdalMultiBand("f141.tif")
print(
    "opened again: band 0 has_map_info",
    m2.raster_image(0).has_map_info,
    "has_rpc",
    m2.raster_image(0).has_rpc,
)

g = geocal.GdalMultiBand("f141b.tif", "GTiff", 10, 10, 2, geocal.GdalRasterImage.Byte)
g.gdal_raster_image(0).set_map_info(mi)
print(
    "\nGdalRasterImage.set_map_info on band 0: band 0 has_map_info",
    g.raster_image(0).has_map_info,
    ", band 1 has_map_info",
    g.raster_image(1).has_map_info,
)
