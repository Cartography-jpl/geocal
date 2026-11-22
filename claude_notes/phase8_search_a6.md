# Phase 8 search, session a6 (independent redo of the threading evaluation's search)

2026-11-22, against `develop_2_0` at `b87d0aceb`. Read-only: greps and reading, no builds, nothing run.
Baseline: `cpp_threading_evaluation.md` (2026-11-09) §3.1–3.8 and the plan's "Phase 8" section. The other
session's notes (`phase8_search_8a.md`) were not read.

File names are given without directory where the name is unique in `lib/` (it almost always is);
`rules/` means `cxx_python_rules/`. Fix size: S = under half a day, M = 1–3 days, L = a week or more.
"RO path" marks what a shared orbit / camera / map info / IGC / DEM touches when only const functions
are called.

Counts now: 129 lines with `mutable` in 42 files (the evaluation had about 110 in 46), 48 "Thread
safety:" comments in 45 headers, and locks or atomics in only four non-test files
(`geocal_thread_pool.{h,cc}`, `geocal_exception.cc`, `rules/lib/serialize_function.cc`).

## 0. The findings that change the picture

1. **The GIL no longer serializes the C++.** `resampler_nb.cc:34,47,52,100,109,119` and
   `misc_array_function_nb.cc:22` bind with `nb::call_guard<nb::gil_scoped_release>`. While one python
   thread is in a `Resampler` call, another python thread can call any geocal function. The evaluation's
   §3.5 and §4.2 ("fine while the GIL serializes python callers") no longer hold: every process-wide
   hazard in §1 below is reachable from two python threads today, and a second python thread that also
   resamples gets "ThreadPool is already being used by another thread".
2. **A python subclass on a worker thread is now a deadlock or a slow path, not a crash.** nanobind's
   trampoline takes the GIL itself (`rules/lib/DirectorNotes.md:98-103`). If the calling thread still
   holds the GIL while it waits for the pool, the worker waits for the GIL forever. So every threaded
   algorithm that can reach a trampoline class must either be bound with `gil_scoped_release` or run
   serially. The opt-in marking still covers it (a python subclass is a different dynamic type), but
   the evaluation's reason has changed.
3. **The per-thread archive base directory exists, and no geocal class uses it.**
   `resolve_archive_path` has zero callers in `lib/` outside the binding file. Every file read still
   goes through the temporary `DirChange` (`rules/lib/serialize_function.cc:369,429,514`), so the
   "clone by serialization" approach is still blocked in worker threads. See §4.
4. **`CameraRadialDistortion` got worse for threads.** `fill_in_max()` now runs on every call and
   starts with `max_rp2 = 0` (`camera_radial_distortion.cc:87-106`), so two threads sharing a camera
   can read a half computed limit: a wrong answer, not a benign double write. Its "Thread safety:"
   comment still says "calculated the first time".
5. **A TSan build is possible with small build changes** (§4.5): `--enable-sanitizers=thread` is
   already accepted, `libtsan` is in the env for gcc 16.2 and clang 22.

## 1. Process-wide state

### 1.1 Statics and globals that change after start-up

| Where | What, hazard | Fix |
|---|---|---|
| `spice_helper.cc:35,37` (`spice_helper.h:138-139`) | `SpiceHelper::kernel_list`, `pid`: every SPICE entry point calls `spice_setup()`, which tests and sets `pid` and may reload all kernels (`:551-570`); `add_kernel` appends to the list (`:499`) | S, with the SPICE lock (§3.1) |
| `spice_helper.cc:153-157` | `short_path()` singleton `SpiceShortPath` (temp directory, `dir_link` map, `file_count`), changed by each `add_kernel` of a long path. New since the evaluation | S, same lock |
| `spice_helper.cc:508` | `add_kernel` does `DirChange d(dir)` (the old one in `dir_change.h:27`, a process `chdir`) around `furnsh_c` | S: give SPICE the absolute or short-link name; then `dir_change.h` is only used by the test fixture |
| `planet_coordinate.cc:61,67-72` | `PlanetConstant::h_map`: `contains` then `operator[]` insert on first use of each NAIF code; reached from every `Planetocentric`/`PlanetFixed` conversion. RO path for planetary work | S: function-local map under a mutex, or fill under the SPICE lock |
| `spice_helper.h:225-235` | `SpicePlanetConstant::filled_in`, `a`, `b`, `esq`, `name` lazy (the entries of `h_map`) | S, with the row above |
| `ogr_coordinate.cc:64-67,73-77` | `init_naif_done` plus three static maps; `init_naif()` is called from `OgrWrapper` set-up (`:196,253`), sets the flag before filling the maps, so a second thread sees `done` with empty maps | S: `std::call_once` or a function-local `static const` |
| `geocal_gdal.cc:254-266` | `gdal_register()`: `static bool registered`, then `GDALAllRegister` and `CPLSetErrorHandler` (process-wide handler). New in this list | S: `std::call_once` |
| `geotiff_file.cc:182-183,200-201,240-241` | three `static bool filled_in` + `static std::vector<geokey_t>` | S: `static const auto v = []{...}();` |
| `rsm_adjustable_parameter_a.cc:170-171`, `rsm_direct_covariance_a.cc:205-206` | same pattern, `std::vector<std::string>` | S |
| `serialize_all_instances.cc:7-8` | same pattern, the instance table (test support, in the library) | S |
| `iterative_morphological_dilation.h:108` (`.cc:26,208`) | static `rand_gen` shared by all objects, used by `std::shuffle` in `frontier_pixel_find` | S: member, seeded from the static seed |
| `vicar_file.cc:61,109-111` | `VicarFile::instance` read and incremented in each open | S: under the VICAR lock (§3.3) |
| `vicar_file.cc:65`, `vicar_lite_file.cc:27` | globals `VicarOgr vogr`, `vlogr`; `from_vicar` reads `tag_to_vicar_name[t]` with the non-const `operator[]` (`vicar_ogr.cc:42-64,230-243`), which inserts on a missing key. The map is `mutable` (`vicar_ogr.h:55`) for no reason. Not in the evaluation | S: `const` map filled in the constructor, `.at()` |
| `msp.cc:7-10` (`msp.h:180-183`) | `Msp::lib_ptr`, `sds`, `sms`, `cs` set by `msp_init()`; `dlopen` at `:100` | leave: MSP stays one thread (rifle only) |
| `geocal_thread_pool.cc:7` | the one `ThreadPool`: one owner thread at a time, nested use throws (`:63-72`). `in_task` is `thread_local` but private | S: see §6 step 1 |

### 1.2 Settings: safe if set before threads start (document, or make atomic)

`Time::toolkit_time_interface` (`geocal_time.h:256`, `.cc:307-315`),
`CartesianFixed::toolkit_coordinate_interface` (`ground_coordinate.h:294`, `.cc:51-55`),
`Rpc::default_coordinate_converter` (`geocal_rpc.h:203`, `.cc:41`), `EciTodBurl::delta_ut1`
(`eci_tod_burl.h:70`), `ArgusOrbit::row_time_tolerance` (`argus_orbit.h:114`),
`Resampler::max_step_ratio_` (`resampler.h:197`, read inside the parallel passes),
`ThreadPool::number_thread_`. Most can be set from python. Size S for all: a usage rule in the
comment; `max_step_ratio_` could be read once before the parallel region.

Already fine: `capture_stacktrace_flag` (`geocal_exception.cc:29`, atomic), `skip_weak_ptr_handling_val`
(`rules/lib/serialize_function.cc:63`, atomic), the temp-file counter (`:252`, atomic).

### 1.3 Not const but never written (make `const`, S)

`TleOrbit::geophs` (`tle_orbit.cc:34`, passed as `double*` to the Fortran `ev2lin_`),
`ContextSqrtDecodeImage::data_value` (`context_sqrt_decode_image.cc:21`).

### 1.4 Binding statics (set at import, under the import lock; fine while there is a GIL)

`rules/lib/director_hook.cc:7,15` (hook pointers), `rules/nanobind/type_registry.h:72` (the type map,
written by each extension module's import, so a downstream module imported while a worker runs
`register_type` lookups would race), `rules/nanobind/cxx_python_rules_nb.h:65`, `blitz_array.h:102`
(module pointers), `rules/lib/blitz_mdspan.h:88`. Per thread already: `director_hook.cc:21`,
`cxx_python_rules_nb.cc:14`, `serialize_function.cc:38`.

### 1.5 Calls that change process state

| Where | Call | Note |
|---|---|---|
| `rules/lib/serialize_function.cc:377,389` | `chdir`/`fchdir` in the temporary `DirChange`, used by every file read (`:429`) and the binary string read with a base directory (`:514`) | The main blocker for loads in threads, §4.2 |
| `dir_change.h:27,39` | `chdir`/`fchdir`; users: `spice_helper.cc:508`, the test fixture | above |
| `geocal_gdal.cc:263` | `CPLSetErrorHandler` (global) | once, with `gdal_register` |
| `hdf_file.cc:60` | `H5::Exception::dontPrint()` on every open: resets HDF5's global error stack printing | S: once |
| `spice_helper.cc:561-562` | `errprt_c`, `erract_c` | under the SPICE lock |
| `msp.cc:100` | `dlopen(RTLD_GLOBAL)` | MSP serial |
| `spice_helper.cc:138` | `mkdtemp` for the kernel links | under the SPICE lock |
| python: `cxx_shelve.py:85,95`, `local_target.py:416,433`, `vicar_interface.py:180,225`, `tempdir.py:104,107`; programs `airmspi_dem`, `mars_generate_rsm`, `abachd` | `os.chdir` | Process-wide; matters now that C++ can run without the GIL (finding 1). List in the docs; `cxx_shelve.py` goes with §4.2 |

Not found in the library (good): `setlocale`, `std::locale::global` (only the test helper
`unit_test_support.h:29-34`), `signal`/`sigaction`, `setenv`/`putenv` (only
`serialize_all_instances_dem.cc:65,72` and `global_fixture.cc:38-39`, test support), `fork`, `system`,
`popen`, `atexit`, `umask`, floating point environment calls. `CLocaleGuard` (`c_locale_guard.h`, new)
uses `uselocale`, which is per thread, so it is safe by design.

## 2. `mutable` members and lazy caches in const functions

### 2.1 On the RO path (orbit, camera, map info, IGC, DEM)

| Class | Where | Hazard | Fix |
|---|---|---|---|
| `QuaternionOrbitData` | `orbit.h:546-553`; `fill_in_ci_to_cf` `orbit.cc:1268-1288`, called at `orbit.h:360,371,535,542`, `orbit.cc:867,888,1021,1047,1105,1118`, and on the *other* object in `interpolate` (`:1331,1402`) | Flag plus quaternions and a `shared_ptr` written on first inertial use. Shared when an orbit hands out stored points. The fill calls SPICE | M: fill eagerly where the object is made from CI data, or `call_once`; needs the SPICE lock first |
| `OrbitQuaternionList` | `orbit_quaternion_list.h:177,182-199`; `.cc:68,71` | `check_lazy_evaluation` assigns into the mutable `std::map` on first use (crash risk). Base of `HdfOrbit`, `OrbitArray`, `PosExportOrbit`, `ArgusOrbit`, downstream orbits | M: per-entry once, or fill under a mutex with a lock-free filled check |
| `OrbitQuaternionListOffset`, `OrbitArray` | `orbit_quaternion_list_offset.cc:56-62`, `orbit_array.cc:33` | put null entries in the map to be filled lazily, so they depend on the row above | with it |
| `CombineOrbit` | `combine_orbit.h:47-48`; `.cc:203,262` | `last_used_index_` and a cached `shared_ptr<Orbit>` written in `orbit_data`. (The lazy sort the evaluation listed is gone.) | S: drop the hint (binary search), or make it a local |
| `OrbitCorrection` (base of `OrbitOffsetCorrection`, `OrbitPiecewiseCorrection`) | `orbit_correction.h:48-49`; `.cc:25-35` | two-flag lazy bool | S: compute in the constructor or `call_once` |
| `TleOrbit` | `tle_orbit.h:61-63`; `.cc:66-84` | lazy elements (and SPICE) | S |
| `Ipi` | `ipi.h:240`; `.cc:383,583` | `last_time` written by every `time`/`time_with_derivative`; also makes the answer depend on call order | S–M: per-call start guess; check results within tolerance |
| `IpiImageGroundConnection` | `ipi_image_ground_connection.h:219`; `.cc:67-106` | `sc_look_vector_cache` resized and filled in a const function | M: build once per subpixel size under a lock, or per-thread front |
| `CameraRadialDistortion` | `camera_radial_distortion.h:106-108`; `.cc:87-106`, read at `:117,133,148,165` | **Every** call rewrites the three members, starting from 0 (finding 4) | S: locals returned from `fill_in_max` |
| `SensrbCamera` | `sensrb_camera.h:176-178`; `.cc:55-128` | the cache code is all commented out; the three mutables are dead (`(void)` casts) | S: delete them |
| `GlasGfmCamera` (its `GlasFa`, `GfmFa` helpers) | `glas_gfm_camera.cc:86,254-259,392-394`; `fill_cache` `:207-252,374-390` | lazy cache with a stale flag set by `notify_update`. No "Thread safety:" comment in `glas_gfm_camera.h` | M |
| `MapInfo` | `map_info.h:312`; `.cc:305-312,323-330` | lazy `resolution_x_`, `resolution_y_` (plain doubles, same value) | S: compute in the constructors and in the three functions that reset them (`:366,385,414`), or two atomics |
| `DemMapInfo` | `dem_map_info.h:180`; `.cc:316-325` | `intersect` sets `outside_dem_is_error_` to false and restores it; a second thread reads the wrong setting at `:58,238,265,413` | S: pass the flag down |
| `SpicePlanetConstant`, `PlanetConstant` | §1.1 | first use per body | S |
| `MspiGimbal` | `mspi_gimbal.h:103-105`; `.cc:69-79,99` | lazy rotation with a valid flag | S (not built on frenchpeas) |
| `RefractionMsp` | `refraction_msp.h:77-78` | twelve scratch doubles written by every refraction call: wrong answers when shared | S: locals or a small struct |
| `Observable<T>` | `observer.h:150-158` | `notify_update_do` cleans dead pointers; only from non-const paths (parameter changes), so a usage rule: no parameter changes in a parallel region | none |
| `ImageGroundConnection::image_coordinate_jac_parm_fd`, `IgcCollection::image_coordinate_jac_parm_fd` | `image_ground_connection.cc:327-345`, `igc_collection.cc:34-49` | **const functions that `const_cast` and change the parameters, then put them back.** Another thread using the same IGC sees perturbed parameters. Not in the evaluation | S: document as exclusive, or M: work on a copy |

### 2.2 Tile and object caches (the evaluation's §3.4 and §3.7 group; all still there)

| Class | Where | Fix |
|---|---|---|
| `TiledFile<T,D>` | `tiled_file.h:249` (`number_swap_`), `:806,808` (`next_swap_`, `tile_`), swap at `:692,772`; `read_ptr` still at `:452,535` (left by 7a.3) | L: shared store + per-thread front (§3.7 of the evaluation) |
| `Gdal<T>` / `GdalBase` | `geocal_gdal.h:307` `mutable GDALRasterBand* raster_band_`; `data_set_` (`:299`) is no longer mutable; `RasterIO` at `:550,572` | lock per **dataset**, not per object: `GdalMultiBand` and `read_all` make several `GdalRasterImage` on one `GDALDataset` (`gdal_raster_image.cc:93,809,829`, `gdal_multi_band.cc:16-81`), and `ArgusOrbitData` keeps one too (`argus_orbit.h:78`, `.cc:195`) |
| `RasterMultifile` | `raster_multifile.h:291-296`; `.cc:25,68-76` | M, as the evaluation; `LocationToFile` no longer needs anything |
| `CalcRaster` | `calc_raster.h:58` (`data`, protected, written by `calc`), `:133-138` | L (the `data` member is the API problem) |
| `CalcRasterMultiBand` | `calc_raster_multi_band.h:39,93-94` | with it |
| `IgcMapProjected` (and the multi band one) | `igc_map_projected.h:45` `ic_line`, `ic_sample` | M: locals in `calc` |
| `DoughnutAverage` | `doughnut_average.h:84` `input_data`, filled in `calc` (`.cc:127-153`). No comment | S: local |
| `IgcCollectionOrbitData`, `IgcCollectionRollingShutter` | `…_orbit_data.h:114`, `.cc:28-35`; `…_rolling_shutter.h:115`, `.cc:28-36` | `igc_cache.resize` plus lazy fill in const `image_ground_connection()`: vector resize under readers | S: build all in the constructor, or a mutex |
| `AirMspiIgcCollection`, `AirMspiOrbit`, `AirMspiL1b1File` | `air_mspi_igc_collection.h:260`; `air_mspi_orbit.h:137-139`; `air_mspi_l1b1.h:98` (`row_number_` lazy, `.cc:124-127`, no comment) | M; not built on frenchpeas, test on rifle |
| `VicarFile` | `vicar_file.h:325,331-333` lazy `map_info_` and sizes (`.cc:492`) | S, under the VICAR lock |
| `VicarTiledFile` | `vicar_tiled_file.h:141` `last_max_index` is never used | S: delete |
| `IbisFile` | `ibis_file.h:280` `ibis_fh_` | VICAR serial |
| `ArgusOrbitData` | `argus_orbit.h:78` lazy `gdal_data_` | S |
| `SpiceKernelList` | `spice_kernel_list.h:45` `loaded_` | S, SPICE lock |

### 2.3 Real scratch state: one object per thread (clone), as the evaluation said

`LsmMatcher` (`lsm_matcher.h:162-175`), `CcorrMatcher` (`ccorr_matcher.h:80`),
`PhaseCorrelationMatcher` (`phase_correlation_matcher.h:78`, only `vmax` now), `DemMatch`
(`dem_match.h:108-124`), `IterativeMorphologicalDilation` (`…dilation.h:116-117`), `IgcRayCaster`
(`result_cache`, non-const functions, `igc_ray_caster.h:116-160`), `Fft2dForward`/`Fft2dBackward`
(`geocal_fft.h`), `Msp` (`msp.h:187` `pes`).

### 2.4 Harmless

`AutoDerivativeRef::grad` (`auto_derivative.h:165`: a reference wrapper), the functor in
`geocal_root.cc:52-54` (a local object), `Msp`'s exception `scratch` (`msp.h:98`, per exception).

## 3. Third-party calls

### 3.1 SPICE (not thread safe at all; no lock exists)

Direct CSPICE calls: `spice_helper.cc` (34 call sites; the class comment at `spice_helper.h:59-66`
is accurate), `geocal_time.cc:200,218,256,281` (`scs2e_c`, `sce2s_c`, `deltet_c` ×2),
`spice_kepler_orbit.cc:95,110,133`, `tle_orbit.cc:77` (`getelm_c`) and `:96` (`ev2lin_`, Fortran with
its own saved state). Indirect, on the RO path:

* `Time::et()` → `SpiceHelper::geocal_to_et` → `unitim_c` (`spice_helper.cc:1080`); `Time::acs()`
  (`geocal_time.cc:276-282`); `Time::time_et`, `time_acs`.
* Every CI ↔ CF conversion through `toolkit_coordinate_interface` (`eci.h:27-78`, `eci.cc:27`,
  `ecr.h:59,69`, `ecr.cc:111,222-264`, `planet_coordinate.h:99-240`, `.cc:204,280`).
* `QuaternionOrbitData::fill_in_ci_to_cf` (§2.1), so any orbit data point used inertially.
* `EciTodBurl` (`eci_tod_burl.cc:51`: `T.et()`, `T.acs()`, and `eos_coords` from the afids carto
  library, whose thread safety I have not checked).
* `OgrWrapper::init_naif`/planet set-up, `SpiceDem`, `SpicePlanetOrbit`, `SpiceOrbit`,
  `SpiceKernelList`.

The statics `m[3][3]`/`m2[6][6]` the evaluation listed are gone (the functions return `Matrix`
values). Fix as the evaluation's option 1: one recursive mutex in `SpiceHelper` taken in every
function that calls `*_c`, with `spice_setup()` and `spice_error_check()` inside the same hold, plus
the four call sites outside the class moved in or locked through a guard type. **M** (about 45 sites).
Fork: `spice_setup` reloads kernels when the pid changes, and the python programs use
`get_context("fork")`; the pool joins its threads after each use, so no worker is alive at a fork.
Keep that property.

### 3.2 GDAL 3.13.3 / PROJ 9.9

* Dataset I/O: `geocal_gdal.h:550,572` (per band), `gdal_raster_image.cc:621` (dataset `RasterIO`),
  metadata reads through `const_cast<GDALDataset&>` (`geocal_gdal.h:592`, `geocal_gdal.cc:638-720`,
  `gdal_raster_image.h:87-154`). One dataset must not be used from two threads; several geocal objects
  can hold the same one (§2.2). `GDALGetThreadSafeDataset` (3.10+) is available now and is not used
  anywhere. **M** with the tile store.
* `OGRCoordinateTransformation`: four per `OgrWrapper` (`ogr_coordinate.h:150-153`), called through
  `const_cast` in const functions (`ogr_coordinate.cc:238,324,350,380,389,600,622,644,663,690`,
  `resampler.cc:324`). Not safe to share; `Clone()` per thread, or a mutex in `OgrWrapper`. Every
  `MapInfo` with an `OgrCoordinateConverter` (any projected map) depends on this for
  `ground_coordinate`/`coordinate`. **M**. The Resampler already keeps the converter out of its
  parallel passes (`resampler.cc:300-302`, comment at `resampler.h:49-54`).
* Opens (`GDALOpen`/`GDALOpenEx`, `geocal_gdal.cc:344-622`, `geocal_gdal.h:400`,
  `cart_lab_multifile.cc:70`) are thread safe in GDAL once the drivers are registered (§1.1).
  `CPLGetLastErrorMsg` (`cart_lab_multifile.cc:43-78`) is per thread in GDAL.
* The VICAR GDAL plugin (`vicar-gdalplugin`) calls the VICAR RTL underneath, so a GDAL read of a VICAR
  file needs the VICAR lock too. Not in the evaluation; worth a check of what the plugin does.

### 3.3 VICAR RTL (not thread safe)

All `zv*`/`zl*` calls are in `vicar_file.{h,cc}` (98), `vicar_argument.{h,cc}` (23),
`vicar_tiled_file.h` (3), with IBIS calls in `ibis_file.cc`. One global mutex taken in those files.
**M** if wanted; "one thread only" (S, document) is enough to start, since `VicarLiteFile` is the
default reader for DEMs.

`VicarLiteFile` itself: a `shared_ptr<std::fstream>` (`vicar_lite_file.h:267`) with seek-then-read in
const read functions when the file isn't memory mapped or is compressed: needs a per-file mutex (S).
The mapped path (`memory_map_array.h:102`) is read only and safe. `VicarLiteFile` has no "Thread
safety:" comment.

### 3.4 HDF5 1.14.6 (conda-forge, `H5_HAVE_THREADSAFE`)

`hdf_file.{h,cc}` (39 uses of the C++ API, which the thread-safe build does not cover by contract).
One `HdfFile` per thread, or a global mutex in `HdfFile` (S–M). No "Thread safety:" comment on
`HdfFile` or `HdfOrbit`. The afids-built HDF5 on rifle is still unchecked.

### 3.5 Boost.Serialization

Type registration is done by static initializers when a library loads (safe once loaded; a downstream
library `dlopen`ed while workers serialize would race). Per archive state is per call. geocal's
additions are per thread or atomic now (the `weak_ptr` record, the base directory, the director hook
depth; the README "Threads" section in `rules/` says writes and reads may run on different threads).
What is left is not Boost: the `DirChange` (§4.2) and each class's `load()` opening files (59 `load`
functions in 51 files).

### 3.6 Python callbacks (nanobind trampolines)

Nine trampoline classes: `Camera`, `Orbit`, `ImageGroundConnection`, `IgcCollection`, `CalcRaster`,
`CalcRasterMultiBand`, `OrbitCorrection`, `WithParameter`, `RsmIndirectCovariance`. See findings 1 and
2. Rule for Phase 8: a binding of anything that waits on the pool needs `gil_scoped_release`;
`linear_gradient_bad_pixel_detection` (`misc_array_function_nb.cc:24-29`) takes `Number_task` and
doesn't have it (harmless today, it calls no python, but it holds the GIL for the whole run).

### 3.7 libc and others

* `getenv` (`cart_lab_multifile.cc:207`, `datum_geoid96.cc:41`, `spice_helper.cc:563-611`,
  `air_mspi_file.cc:71-98`, `msp.cc:95,486`): safe unless something calls `setenv`; python's
  `os.environ[...] = ` does, from another python thread. Low risk, document.
* `readdir` (`spice_helper.cc:617`): safe on glibc for separate `DIR*`.
* `strerror` (`vicar_lite_file.cc:123`, `spice_helper.cc:141`, `geocal_temp_file.cc:27`,
  `dir_change.h:24,43`): thread safe in glibc 2.32+, not by POSIX. S: `std::system_category().message`.
* Not found: `rand`, `strtok`, `localtime`, `gmtime`, `asctime`, `ctime`, `tmpnam`.
* Blitz 1.0.2 in the env is the **afids-built** package (`libblitz-1.0.2-hb0f4dca_1002`, local
  channel) and defines `BZ_THREADSAFE` (pthread mutex per memory block). So the evaluation's
  "afids build unchecked" is answered for frenchpeas; configure checks it (`AC_BLITZ_THREADSAFE`,
  `configure.ac:71`). The mutex per array copy is a scaling cost for `AutoDerivative` code.
* pocketfft: `POCKETFFT_NO_MULTITHREADING`, plan cache behind its own mutex (`geocal_pocketfft.h:6-13`).
* Eigen, muparser (no longer used: no `mu::Parser` in `lib/`), Boost.Geometry R-tree: fine.
* OpenBLAS in the env is the pthreads build; `run_test_suite.sh` sets one BLAS thread for tests. A
  threaded geocal algorithm calling BLAS from N threads multiplies threads (performance, not safety).
* `Exception` captures a stack trace on construction (`geocal_exception.cc:72-95`). Code that throws
  per pixel inside a parallel region (DEM outside, IGC failed) will scale badly: unwinding and the
  capture both take process-wide locks in glibc/libgcc. Performance only; measure in step 6.

## 4. The prerequisites the plan names

### 4.1 Phase 1 item 10 "Thread safety:" comments

Present on 48 classes. Checked against the code:

| Status | Classes |
|---|---|
| **Wrong now** | `CameraRadialDistortion` (`camera_radial_distortion.h:23-25`: says first use; it is every call, finding 4) |
| Accurate | `SpiceHelper`, `SpicePlanetConstant`, `SpiceKernelList`, `TleOrbit`, `QuaternionOrbitData`, `OrbitQuaternionList`, `CombineOrbit` (the sort is gone, the text only names the cache), `OrbitCorrection`, `Ipi`, `IpiImageGroundConnection`, `MapInfo`, `DemMapInfo`, `Dem`, `RasterImage`, `TiledFile`, `RasterMultifile`, `CalcRaster`, `CalcRasterMultiBand`, `IgcMapProjected`, both `IgcCollection*`, the matchers, `DemMatch`, `RefractionMsp`, `IterativeMorphologicalDilation`, `OgrWrapper`, `CoordinateConverter`, `LocationToFile`, `Fft2d*`, `ThreadPool`, `Resampler`, `Observer`/`Observable`, `Exception`, `GenericObject`, `GenericObjectMap`, `Printable`, `VicarFile`, `IbisFile`, `ArgusOrbitData`, `MspiGimbal`, `AirMspiOrbit`, `AirMspiIgcCollection` |
| **Missing** (has a mutable cache or a non-thread-safe library and no comment) | `GlasGfmCamera`, `SensrbCamera` (dead members), `DoughnutAverage`, `VicarOgr`, `VicarTiledFile`, `Gdal<T>`/`GdalBase`/`GdalRasterImage`/`GdalMultiBand` (only named inside `TiledFile`'s comment), `VicarLiteFile`, `VicarArgument`, `HdfFile`, `HdfOrbit`, `GeotiffFile`, `AirMspiL1b1File`, `Msp`, `IgcRayCaster`, `PlanetConstant`, `OrbitArray`/`OrbitQuaternionListOffset` |
| Missing "depends on the derived class" | `Camera`, `Orbit`, `ImageGroundConnection`, `IgcCollection`, `Refraction`, `TimeTable` (`Dem`, `RasterImage`, `CoordinateConverter` have it) |
| Not said anywhere | the two `image_coordinate_jac_parm_fd` functions change the object (§2.1) |

The item's own rule ("every class with a `mutable` member changed without a lock has its note") is
not fully met: 10 files have `mutable` and no note (`doughnut_average.h`, `vicar_ogr.h`,
`vicar_tiled_file.h`, `geocal_gdal.h`, `glas_gfm_camera.cc`, `sensrb_camera.h`, `auto_derivative.h`,
`geocal_root.cc`, `air_mspi_l1b1.h`, `msp.h`; three of them harmless, §2.4).

### 4.2 Per-thread archive base directory in place of `DirChange`

**Half done.** The mechanism is in (`thread_local archive_base_dir`, `ArchiveBaseDirectory`,
`resolve_archive_path`, `rules/lib/serialize_function.cc:38-60`). No geocal class calls
`resolve_archive_path`, and the temporary `DirChange` is still in both read paths (`:429`, `:514`),
marked "GEOCAL ONLY, TEMPORARY". `cxx_shelve.py:85` still `os.chdir`s. So today:

* a load in a worker thread changes the directory of the whole process (and a relative file name
  opened by another thread at that moment resolves wrongly);
* the clone-by-serialization helper works only for string archives with no base directory (that
  path, `serialize_read_binary_generic_string(Data)` at `:500-506`, has no `DirChange`), and only if
  the cloned classes hold absolute file names.

Work left: each class that opens a file named in an archive calls `resolve_archive_path` (the GDAL
and VICAR images and DEMs, `VicarLiteFile`, `HdfFile`/`HdfOrbit`, `CartLabMultifile` and the
multifile DEMs, `DatumGeoid96`, `DidDatum`, `ArgusOrbit`, `PosExportOrbit`, `Quickbird*`, `SpiceOrbit`
kernels, the AirMSPI classes, `IbisFile`), then remove the `DirChange` and the shelve `chdir`.
**M–L** (about 25 classes; the golden archive tests cover most). This was planned as Phase 6 work and
was carried over.

### 4.3 pocketfft

Done (7a.2). No FFTW anywhere in `lib/`. `PhaseCorrelationMatcher::match` uses a `thread_local`
buffer (`phase_correlation_matcher.cc:181`); the matcher object is still one per thread because of
`vmax`. Tests: `phase_correlation_matcher_test.cc`, `geocal_fft_test.cc` use threads.

### 4.4 Boost.Geometry R-tree

Done (Phase 2). `LocationToFile` has no `mutable` and a correct comment (`location_to_file.h:21-23`).
`RasterMultifile`'s own cache is unchanged (§2.2).

### 4.5 A TSan build

Possible; nothing blocks it outright. What exists and what is missing:

* `--enable-sanitizers=thread` is accepted by `GEOCAL_CHECK_OPTIONS`
  (`config/m4_local/geocal_checks.m4:33-66`) and would add `-fsanitize=thread` to compile and link.
  It can't be combined with `address` (compiler rule), so it is a separate build directory
  (`build-tsan`).
* `libtsan.so.2` is in the pixi env for gcc 16.2, and clang 22's `libclang_rt.tsan` too.
* Missing, all S: the preload list only knows `address:asan` and `undefined:ubsan` (`:68-73`); add
  `thread:tsan`. `common.am:50-56` sets only ASan/UBSan/LSan options; add `TSAN_OPTIONS`
  (`suppressions=script/tsan.supp`, `second_deadlock_stack=1`, `history_size`) and a `script/tsan.supp`.
* Expected noise: the conda libraries (GDAL, HDF5, OpenBLAS's own threads, python) are not
  instrumented, so races inside them aren't seen and their mutexes can give false reports; Blitz and
  Boost.Asio are header code and are instrumented. Start with the C++ tests only
  (`geocal_test_all --run_test=...` for the suites that use threads: `geocal_thread_pool`,
  `resampler`, `misc_array_function`, `geocal_fft`, `phase_correlation_matcher`, `rsm_id`,
  `weak_ptr_serialize_support`), then add the shared-object hammer tests as they are written. Python
  under TSan (preload into an uninstrumented interpreter) is possible but noisy; leave it for last.
* Two things to check when it is first built, which I could not check read-only: the kernel's
  `vm.mmap_rnd_bits` (TSan fails at start with "unexpected memory mapping" when it is above 28 on
  some kernel/runtime pairs; `/proc/sys/vm/mmap_rnd_bits` is not readable here, `setarch -R` is the
  workaround), and compile time (the vptr/long-chain problem was UBSan's, so TSan should be fine).
* `-O1 -g` is the usual TSan setting; the debug build's `-O0` makes the C++ tests about 10× slower
  again.

## 5. Changes since 2026-11-09

### 5.1 New, not in the evaluation

1. GIL released in the Resampler and `array_local_median` bindings (finding 1).
2. nanobind trampolines take the GIL: deadlock instead of crash (finding 2).
3. `gdal_register()`'s static flag (`geocal_gdal.cc:256`).
4. Globals `vogr`/`vlogr` with a mutable map read through `operator[]` (§1.1).
5. `short_path()` singleton and the `DirChange` in `SpiceHelper::add_kernel` (§1.1).
6. `image_coordinate_jac_parm_fd` changing parameters through `const_cast` (§2.1).
7. `CameraRadialDistortion` recalculating into members on every call (finding 4).
8. One `GDALDataset` shared by several geocal objects, so the lock is per dataset (§2.2).
9. `Resampler::max_step_ratio_` static setting (§1.2).
10. `DoughnutAverage::input_data`, `AirMspiL1b1File::row_number_`, `IgcCollection*::igc_cache`
    resize (§2.2): the evaluation named the collections but not the resize.
11. `H5::Exception::dontPrint()` per open; the VICAR GDAL plugin reaching the RTL through GDAL.
12. `Exception` stack capture as a scaling cost (§3.7).
13. `VicarLiteFile`'s non-mapped stream reads need a per-file lock (the evaluation said this in §3.7;
    there is still no comment in the class).

### 5.2 Listed in the evaluation, gone now

| Evaluation item | Now |
|---|---|
| `magnify_bilinear.cc` static `ln`, `smp` | gone (locals, `magnify_bilinear.cc:48-72`) |
| `SpiceHelper::m[3][3]`, `m2[6][6]` | gone (return by value) |
| FFTW planner | gone (pocketfft) |
| libsdbx `mutable tree rtree` | gone (Boost.Geometry) |
| GSL | gone (Eigen) |
| `CombineOrbit` lazy sort, `is_sorted_` | gone; the index hint remains |
| `SensrbCamera` lazy maximum | dead code; members remain |
| `geocal_gdal.h` mutable `data_set_` | no longer mutable; `raster_band_` still is |
| SWIG directors without the GIL | replaced by trampolines (finding 2) |
| `serialize_function` statics (`ptr_referenced` set and mutex, `ptr_serialize_depth`) | per thread / atomic |
| `boost::format` statics in the RSM writers | `constexpr std::string_view` formats |
| `DirChange` in archive loading | still there (temporary copy), §4.2 |
| OpenMP flags without `AC_OPENMP` | unchanged: `geocal.am:23,51,103` still use `$(OPENMP_CFLAGS)`; no OpenMP code in `lib/` (S: remove the three uses) |

Still exactly as the evaluation says: `ogr_coordinate` statics, `geotiff_file.cc` and the two RSM
`filled_in` statics, `serialize_all_instances.cc`, `PlanetConstant::h_map`, `rand_gen`,
`VicarFile::instance`, the settings in §1.2, `ThreadPool` nested use, and all of §2.2.

## 6. Order of work (my view)

1. **TSan build first** (S, §4.5), with the existing threaded tests. It costs a day and every later
   step gets checked by it. Also fix the two comment errors and add the missing comments (§4.1) so
   the documented state is right before it changes.
2. **`ThreadPool` policy** (S): nested `parallel_row_blocks` runs serially inside a task instead of
   throwing; decide what a second owner thread does now that python threads can arrive at the same
   time (wait on a mutex rather than throw is my suggestion); write the binding rule
   (`gil_scoped_release` on anything that waits on the pool).
3. **Process-wide state** (§1.1, about 2 days): the `filled_in` statics, `init_naif`, `gdal_register`,
   `h_map`, `rand_gen`, `vogr`, constants. Mechanical, each with a small hammer test under TSan.
4. **SPICE lock** (M, §3.1). Before the orbit caches, because `fill_in_ci_to_cf` calls SPICE.
5. **RO-path caches** (§2.1, about a week): `CameraRadialDistortion` and `DemMapInfo::intersect`
   first (wrong answers, tiny fixes), then `MapInfo`, `OrbitCorrection`, `CombineOrbit`,
   `RefractionMsp`, `Ipi`, `QuaternionOrbitData`, `OrbitQuaternionList`, `IpiImageGroundConnection`,
   `GlasGfmCamera`, the `OgrWrapper` transformations.
6. **Opt-in marking and `parallel_row_blocks_with`** (evaluation §3.6), now that some classes can
   honestly be marked. One real algorithm converted here as the proof (my pick: `RsmGrid`/RSM fitting
   or `IgcMapProjected` rows over a `MemoryDem`/`SimpleDem`, which needs no tile work).
7. **`resolve_archive_path` in the classes, remove `DirChange`** (§4.2). Needed before the clone
   helper is usable for file-backed objects; independent of 3–6, so it can go earlier if the clone
   approach is wanted sooner. Then the per-thread copy helper.
8. **Tile store** for `TiledFile` (with the per-dataset GDAL lock or `GDALGetThreadSafeDataset`),
   then `RasterMultifile`, then `CalcRaster` (L). Benchmark the single thread hit path before and
   after.
9. **Algorithms**, one at a time, each with a serial-versus-parallel test and a TSan run.

VICAR RTL, HDF5 and MSP: document as one thread only in step 1 and leave them, unless step 8 shows a
VICAR or HDF backed image in a hot path.

Rough total for 1–8: about the evaluation's 5 weeks. Step 7 is the part the evaluation assumed an
earlier phase would have finished.
