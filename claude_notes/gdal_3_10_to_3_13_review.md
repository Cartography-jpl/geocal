# GDAL 3.10 to 3.13: changes that could affect geocal, EMIT, ECOSTRESS and AFIDS

Written 2026-11-26 (frenchpeas), from the GDAL NEWS for 3.10.0 through 3.13.3 and the migration guide, after the
VRT/VICAR plugin problem (`vrt_multithread_vicar_plugin_issue.md`). geocal, ecostress-level1, emit, afids-repo and
vicar-gdalplugin were searched. AFIDS reaches GDAL only through geocal and the VICAR plugin.

## Likely to affect us

1. **Multithreaded VRT reads (3.10, default `VRT_NUM_THREADS=ALL_CPUS`) reach the VICAR plugin in many places**, not
   only `CartLabMultifile::create_subset_file`. Reproduced on frenchpeas: every threaded read of a VRT over two BASIC
   compressed VICAR tiles either failed ("not recognized as being in a supported file format") or silently gave
   wrong pixels; one thread was always right.
   * In process: any `GdalRasterImage("x.vrt")` or `gdal_create_copy` from a VRT (EMIT
     `emit_kmz_and_quicklook.py:96-115` through `gdal_to_erdas`; `python/geocal/gdal_to_erdas_file.py`). geocal's
     deny list (VRT) only serializes geocal's own threads, not the VRT driver's.
   * Command line: `gdalbuildvrt -separate *.img` + `gdal_translate` in ECOSTRESS
     (`l1b_geo_generate_kmz.py:93-126`, `l1ct_generate.py:312-317`, `l1cg_generate.py:192-212`,
     `l1b_geo_generate_map.py:238`) and EMIT (`emit_kmz_and_quicklook.py:60-150`). **Corrected 2026-11-27:** these
     aren't exposed. GDAL threads a VRT read only when it is at least 1 Mpixel and two or more non-overlapping simple
     sources contribute (`CanMultiThreadRasterIO`; details in `vrt_multithread_vicar_plugin_issue.md`, "When GDAL
     actually reads VRT sources in parallel"); each band of a `-separate` VRT has one source. ECOSTRESS's PNG and KMZ
     were identical to the one thread output. Likewise `create_subset_file` takes the threaded path only when it
     downsamples (EMIT's band 3/4 at 2x; not ECOSTRESS's band 62 at native resolution).
   * Fixes: vicar-gdalplugin 1.14 (the RTL mutex; geocal's `env/linux` requires it since `3c1a941ba`), and
     geocal's `create_subset_file` sets `VRT_NUM_THREADS=1`. A process wide `VRT_NUM_THREADS=1` in geocal was
     considered and dropped once the plugin was fixed.
   * Already fixed in 3.13.3: 3.10.0 to 3.12.0 VRT threading could vary pixels where sources join off the integer
     grid, any driver (3.12.1).
2. **Resampling happens in the output buffer type (3.13.0, #14221).** `create_subset_file`'s `-r average` VRT read
   through `gdal_translate -ot Int16` (ECOSTRESS `l1b_proj.py:155-195`, `l1b_geo/l1b_orthobase:46`, EMIT
   `l1_osp_dir.py:199`) averages in Int16 rather than the source type; probably the same integers, not guaranteed.
   No command line switch back (`bOperateInBufType` is C API only). Check: diff an ortho base subset (not aligned with
   the tiles) made with GDAL 3.9.2 against 3.13.3; add pixel value checks to `cart_lab_multifile/create_subset`'s
   `-ot Int16 -outsize 50% 50% -r average` case, with an unaligned subset and x.5 averages.
3. **`.img` driver choice.** 3.13.0 MiraMonRaster can also create, so writing `*.img` without `-of` has two
   candidates (HFA, MiraMon). All calls found name the driver; keep it that way. 3.13.0 `GDALOpenEx` allows excluding
   a driver (`-MiraMonRaster` in the allowed list), a neater workaround for `gdal_miramon_img_update.md`.

## Worth a test

4. HDF-EOS grids through the HDF5 driver (3.12.0 HDF5EOS in VIIRS products, 3.12.2 GEOLOCATION instead of GCPs on
   swaths, 3.13.0 multidim HDF5EOS SRS). ECOSTRESS takes `map_info` from `HDF5:"...":/HDFEOS/GRIDS/...`
   (`l2ct_generate.py:197-200`, 618-674); geocal reads GCPs (`gdal_raster_image.cc:458-472`). Compare `map_info` of an
   L1CG and an L2G LSTE file under 3.9.2 and 3.13.3.
5. `gdalbuildvrt` keeps band descriptions and metadata (3.13.0, #3627): may reach VICAR/PNG/KMZ outputs and
   `.aux.xml`. Compare `gdalinfo` and labels of a `create_subset_file` VICAR output.
6. Nearest neighbour rounding in VRTs (3.12.1, #13464): browse images (`gdal_translate -outsize` on VRTs) may move a
   pixel; matters only for golden browse files.
7. SRS reading: 3.10.0 HFA strips TOWGS84 for known datums (FindBestMatch); 3.12.0 GTiff identifies CRSs without a
   code from the PROJ db. `GdalBase::map_info()` (`geocal_gdal.cc:204-232`, `IsSame(WGS84)`, `GCS_` names) and
   `OgrWrapper::init` (`ogr_coordinate.cc:303-312`, NAIF body from the GEOGCS name) depend on these. Check the
   converter class and NAIF code for EMIT/ECOSTRESS Erdas `.img`, a GeoTIFF without an EPSG code, and `GCS_Mars` files.
8. geocal's thread safety deny list (`geocal_gdal.cc:144-146`) could add S102, S104, S111 (HDF5 based) and GTI,
   STACIT, STACTA (open other files, GTI threads itself since 3.10). Unlikely inputs, cheap.

## Probably fine (checked)

Python exceptions (no default change before 4.0); `ogr.Driver` removal (3.10) doesn't touch `shape_file.py:54`; the
3.12 `GDALGeoTransform` and 3.13 `CSLConstList` changes (geocal uses the `double*` wrappers and `auto`; no class
derives from a GDAL class; the plugin already overrides the new signatures); `Transform` returning FALSE if any point
fails (3.11; single point calls check it, `lat_lon_coordinate_convert` keeps HUGE_VAL); `importFromEPSG` trying ESRI
codes (3.10.1); other threading is opt in (`GDAL_OF_THREAD_SAFE`, GTiff `NUM_THREADS`, 3.13 threaded statistics only
for bands that allow it); `GDT_Byte` alias of `GDT_UInt8`; Float16 GTiff (3.11) would throw "Unrecognized data type"
in `gdal_raster_image.cc:362-393` but we have none; nodata copy rule (3.11); NITF RPC/TRE reading; ENVI BSQ
regression (3.12.2) fixed in 3.13.3, so no env should sit at 3.13.0 to 3.13.2; `GDAL_CACHEMAX` units.
