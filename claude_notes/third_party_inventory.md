# Third party libraries: what is process wide, who gets in, who holds which lock

Step T0 of `third_party_testing_plan.md` (Phase 10 step F14). Written 2026-11-29 by the Fable session
(geocal-repo-a6) from the source at `58c3f4d24` and the pixi env of that date (GDAL 3.13.3, HDF5 built thread
safe, vicar-gdalplugin 1.14). **Keep it current**: a new way into one of these libraries, a new lock, or a
threading setting we start to depend on is a row here, and the env update procedure (section 7 of that plan)
checks the last table against the new env.

The rule this table should make checkable: **no code that runs in threads reaches a process wide library except
under that library's one lock.** Where the table says "two locks" or "no lock" the rule doesn't hold today, and
the column says what keeps it from mattering.

## 1. The libraries and their locks

| Library | Why it is process wide | Ways in | Lock | Gaps |
|---|---|---|---|---|
| **VICAR RTL** (`vicar-rtl`) | Global unit tables, static buffers; not thread safe at all | (a) geocal directly: `VicarFile` (`lib/CartLab/vicar_file.cc`, 25 places), so `VicarRasterImage`, `VicarDem`, `VicarMultiFile`, the label conversion in `vicar_ogr.cc`. (b) `IbisFile` (`lib/CartLab/ibis_file.cc`, the IBIS part of the RTL). (c) The GDAL plugin `gdal_vicar.so` (vicar-gdalplugin), for any GDAL open of a VICAR file: `GdalRasterImage`, `osgeo.gdal` from python, the GDAL command line tools, and **GDAL's own worker threads** (VRT sources, `gdalwarp -multi`). (d) VICAR programs run as processes (`vicarb`, `picmtch5` through its file reads): other processes, no concern | (a) geocal's `serial_io_mutex()` (`raster_multifile.h:125`, recursive, process wide). (c) the plugin's own `VicarFile::rtl_mutex()` (from 1.14) | **Two locks**: a geocal thread in (a) and a GDAL worker in (c) are not kept apart. Nothing in geocal does both at once today (the thread that reads a VRT waits inside GDAL; geocal's own threads never use VICAR: the driver is on the deny list, and `VicarRasterImage` is not marked thread safe). Python threads or a derived class elsewhere could. One lock in the RTL itself would close it (maintainer, 2026-11-29: for later). **(b) has no lock**: `IbisFile` is not marked thread safe, so geocal's threads don't use it, but an `IbisFile` in one python thread and a VICAR read in another are not kept apart. **Plugin older than 1.14**: no lock in (c) at all, wrong pixels (`vrt_multithread_vicar_plugin_issue.md`); the env pins `>=1.14`, the conda package should too |
| **CSPICE** (`cspice`, conda-forge) | Global kernel pool, global error state, f2c statics | `SpiceHelper` (`spice_helper.cc`), used by time conversion, the frame conversions of `Eci`, `EciTod`, the planet classes, `SpiceOrbit`, `SpiceKernelList`; the NAIF tables of `ogr_coordinate.cc` | `SpiceHelper::spice_lock()` (`spice_helper.cc:46`, recursive, taken in every wrapper before the call and held through `spice_error_check`; released around a fork by `pthread_atfork`). `naif_mutex` (`ogr_coordinate.cc:75`) for the planet tables | python packages that load CSPICE themselves (`spiceypy`, if anyone imports it in the same process) share the pool and take no lock. Not in the env's geocal code |
| **HDF5** (C library, and its C++ API) | Global property lists, identifier tables | (a) geocal's `HdfFile` (`lib/GeoCalCore/Support/hdf_file.cc`) through the C++ API; `HdfOrbit`. (b) GDAL's HDF5, netCDF, KEA and BAG drivers (plugins `gdal_HDF5.so`, `gdal_netCDF.so`, `gdal_KEA.so`). (c) `h5py` from python (`python/geocal`, ECOSTRESS). (d) HDF-EOS5 | The library's own global lock when built thread safe (the env's is: `libhdf5.settings`, "Threadsafety: yes"). GDAL adds its own for its calls | The C++ API is not covered by the thread safe build, so `HdfFile` is documented and marked not thread safe (one `HdfFile` from one thread). The four GDAL drivers are on geocal's deny list for the same reason. **Depends on the env**: an HDF5 built without thread safety makes (b) and (c) from threads unsafe with nothing in geocal noticing; configure doesn't check it (it does check Blitz) |
| **HDF-EOS5, HDF-EOS2, HDF4** | Built on HDF5 and HDF4 with their own tables; HDF4 not thread safe | GDAL's HDF4 driver (`gdal_HDF4.so`); the MSPI classes through MSPI-Shared (rifle) | none of ours; `HDF4`, `HDF4Image` on the deny list | not used from geocal's threads |
| **GDAL** | The driver manager, the block cache (`GDAL_CACHEMAX`), the config options, the global thread pool, the dataset pool VRT uses for its sources | `GdalBase` and everything on it (`geocal_gdal.h`); `osgeo.gdal` and `osgeo.ogr` in python; the command line tools run as processes; the OGR coordinate transformations | One recursive mutex per `GDALDataset` (`gdal_dataset_mutex`, `geocal_gdal.h:118`), taken by every geocal call into the dataset; lock order `serial_io_mutex()` then the dataset's, never the reverse. Datasets of the drivers on the deny list (`GdalBase::driver_thread_safe`, `geocal_gdal.cc:144`: VRT, DERIVED, VICAR, HDF4, HDF4Image, HDF5, HDF5Image, netCDF, KEA, BAG) are read under `serial_io_mutex()` instead | The deny list is kept by hand: a new GDAL driver built on VRT, HDF or another serial library has to be added. `osgeo` calls from python on a dataset geocal also holds take no geocal lock. GDAL's worker threads are not ours: see section 2 |
| **PROJ** (under OGR) | Contexts and a global grid cache | `OgrCoordinate`, `OgrCoordinateConverter` (`ogr_coordinate.cc`), `MapInfo` with a projected converter, `gdalwarp` | A per thread copy of the transformation objects (`ogr_coordinate.cc:374`, `clone_mutex` for making the copy), since an `OGRCoordinateTransformation` can't be shared between threads | The data version (`proj.db`, the grids) is the env's: a numeric change comes in with an env update and only the old against new comparison (T3) sees it |
| **OpenBLAS, OpenMP** | Their own thread pools | numpy and scipy in python; Eigen is used without them | `lib/run_test_suite.sh` sets `OPENBLAS_NUM_THREADS=1` and `OMP_NUM_THREADS=1` for the tests | In production they are whatever the user has; results don't depend on them, only load |
| **Blitz++** | Reference counts of arrays, atomic only with `BZ_THREADSAFE` | every class that copies an array | configure checks `BZ_THREADSAFE` (`config/m4/ac_blitz_threadsafe.m4`) and geocal marks nothing thread safe without it | the afids `libblitz` build is the one with it; pinned in `env/*/pixi.toml` |
| **Python** | The interpreter | trampolines of python subclasses, `boost_pcall` | the GIL; an object with a python part is never marked thread safe, so geocal's pool runs it serially | — |

## 2. Threads that are not ours

| Who starts them | When | What they can reach | Settings |
|---|---|---|---|
| GDAL's VRT driver (from 3.10) | A read of at least 1,000,000 pixels from a VRT band with two or more simple sources that don't overlap (0.1 pixel of slack) and are distinct datasets, when `VRT_NUM_THREADS` (then `GDAL_NUM_THREADS`, then all CPUs) allows more than one. Not for native resolution block reads (128 x 128), not for `-separate` VRTs (one source per band), not when tiles overlap by a column | Any driver under the VRT, the VICAR plugin among them. Seen in process: a `GdalRasterImage` read of a mosaic VRT over VICAR tiles leaves 3 pool threads (`tier_a.py`, 2026-11-29) | `VRT_NUM_THREADS`. geocal sets it to 1 only inside `CartLabMultifile::create_subset_file` (`cart_lab_multifile.cc:713`, a `CPLConfigOptionSetter` around that one read). **Not set process wide, by decision** (maintainer, 2026-11-29: it would slow thread safe formats, in other repositories' classes too); the plugin's lock is what makes the VICAR case right |
| `gdalwarp -multi -wo NUM_THREADS=n` | `python/bin/mars_nest:282` runs it with 20 threads (a process of its own) | The drivers of its input and output files: the plugin if either is VICAR | the command line |
| GDAL GTiff `NUM_THREADS`, `GDAL_NUM_THREADS` | Only if someone sets them; geocal doesn't | compression and decompression inside the GTiff driver only | — |
| OpenBLAS, OpenMP | numpy and scipy linear algebra | nothing of ours | `OPENBLAS_NUM_THREADS`, `OMP_NUM_THREADS` |
| geocal's `ThreadPool` | The parallel reads and the tie point and bundle adjustment code, for objects whose `thread_safety()` says so | Only classes marked `GEOCAL_THREAD_SAFE`; the serial libraries above only under their lock (`RasterMultifile` under `serial_io_mutex()`) | `ThreadPool::number_thread`, the `number_task` arguments |

## 3. Thresholds: how small a test can be and still reach the path

| Path | Threshold | Tier A size that reaches it |
|---|---|---|
| VRT threaded mosaic read | 1,000,000 pixels in one request, two sources | 2 x 2 tiles of 1,000 x 1,000 read whole (the 2,000 x 2,000 of `tier_a.py`) |
| GDAL block cache eviction | `GDAL_CACHEMAX`, by default 5 percent of memory (several hundred MB here) | not reached by tier A; tier B (`large_file.py`, 4.9 and 9.8 thousand million pixels, sparse) reaches it |
| 32 bit pixel and byte offsets | 2^31 and 2^32 pixels or bytes in a file | tier B: 70,000 x 70,000 with marks on both sides of 2^30, 2^31 and 2^32 |
| BigTIFF | a file over 4 GB | tier B (sparse: 105 MB of real disk for all of it) |
| VICAR RTL compressed read | any BASIC or BASIC2 file; the decompression buffer is per unit | tier A (three types, both compressions) |
| GDAL overviews | only when a file has them and the read is decimated | **not in tier A yet**: no generated file has overviews, and no read is decimated or enlarged (the plan's "Request" row) |
| geocal tile cache (`TiledFile`, `shared_tile_cache.h`) | `number_tile` tiles of the tile size | tier A's 7 tile route |

Measured for tier A as it is (`tier_a.py`, size 2,000, 5 repeats): 143 files, 705 file and route pairs, every
pixel compared, all right. Not measured yet: its run time and disk use at that size (to do when it is made a
test target), and the cases the plan lists that it doesn't have: decimated and enlarged reads, overviews,
nodata regions, UTM and planet maps, pixel as point.

## 4. What an env update has to check against this file

1. The plugin version is still at least 1.14, and the plugin loaded is the env's (`gdalinfo --format VICAR`).
2. HDF5 is still built thread safe (`grep -i threadsafety $CONDA_PREFIX/lib/libhdf5.settings`).
3. `libblitz` is still the afids build with `BZ_THREADSAFE` (configure fails the thread tests otherwise).
4. The GDAL release notes for new threading (a new default like 3.10's VRT threads is a row in section 2) and
   for new drivers built on VRT, HDF or netCDF (a name for the deny list).
5. The list of GDAL plugins in `$CONDA_PREFIX/lib/gdalplugins` against the previous env's.
