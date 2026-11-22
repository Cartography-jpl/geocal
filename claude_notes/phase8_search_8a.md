# Phase 8: the threading search redone (geocal-repo-8a, 2026-11-22)

Compared with the a6 search and merged into `phase8_threading_plan.md`; two corrections from that comparison are marked below.

The plan's Phase 8 section says to redo `cpp_threading_evaluation.md`'s search (2026-11-09) against the code as it
is when the phase starts. This is that search, on `develop_2_0` at `b87d0aceb`. geocal-repo-a6 did the same search
on its own (`phase8_search_a6.md`); the two are compared before the detailed plan is written.

Sizes: S is under a day, M is 1–3 days, L is a week or more.

## 1. What changed since the evaluation

| Evaluation item | Now |
|---|---|
| `magnify_bilinear.cc` static `ln, smp` (§3.1) | **Gone**: per call vectors. |
| `SpiceHelper` static `m[3][3]`, `m2[6][6]` (§3.1) | **Gone.** |
| `DirChange` in archive loading (§3.1, §3.4 blocker for clone per thread) | **Still there** (corrected after comparing with the a6 search; my grep output was cut off): the `thread_local archive_base_dir` exists (`cxx_python_rules/lib/serialize_function.cc:38`), but no geocal class calls `resolve_archive_path` and the temporary `DirChange` is in both read paths (`:429`, `:514`). Clone per thread through serialization is still blocked for file backed objects. |
| FFTW planner (§2) | **Gone**: pocketfft (Phase 7a.2). `PhaseCorrelationMatcher` has a `thread_local` buffer (`phase_correlation_matcher.cc:181`); one matcher is still for one thread (`correlation_last_match`). |
| libsdbx R*-tree in `LocationToFile` (§2) | **Gone**: Boost.Geometry R-tree (Phase 2); const queries safe. |
| `geocal_gdal.h` mutable `data_set_` (§3.4) | Now RAII (Phase 7a.1); only `mutable GDALRasterBand* raster_band_` (`geocal_gdal.h:307`) is left. A dataset still can't be used from two threads at once. |
| SWIG directors, GIL always held (§1, §3.5) | **Changed**: nanobind. The GIL is released (`nb::call_guard<nb::gil_scoped_release>`) for the `Resampler` calls (`resampler_nb.cc`, 6) and `misc_array_function_nb.cc:22`. nanobind trampolines take the GIL themselves when C++ calls a python override, so a python subclass reached from a pool thread works, serialized. §3.5 needs rewriting for nanobind. |
| GSL (§2) | **Gone**: Eigen (Phase 3). Per call objects; nothing global. |
| GDAL 3.11 | Now 3.13.3. |
| HDF5 thread safe build | Still `H5_HAVE_THREADSAFE 1` in the pixi env. |
| Blitz `BZ_THREADSAFE` | Still configured. |
| "about 110 `mutable` in 46 files, 45 non const statics" | 106 `mutable` in 42 files (`grep '^\s*mutable '`, tests excluded); about 30 non const data statics (list in §2). |

New since the evaluation:

* `serialize_function.cc:252` static `std::atomic` counter, `director_hook.cc:21` and
  `weak_ptr_serialize_support.cc:12` `thread_local`: already thread aware (the skeleton's work).
* `geocal_exception.cc:29` `std::atomic<bool> capture_stacktrace_flag`: fine.
* `director_hook.cc:7,15`: static hook pointers, set once at module import. Fine if set before threads.
* `geocal_root.cc:52-54` and `auto_derivative.h:165`: mutable members of a per call functor and of the
  `AutoDerivativeRef` proxy. Not shared; no hazard.
* `spice_kernel_list.h:45` `mutable bool loaded_`: under the SPICE lock.
* `vicar_ogr.h:55`, `ibis_file.h:280`, `air_mspi_l1b1.h:98`: VICAR/IBIS/MSPI, serial anyway.

## 2. Process wide state (needed for any threading)

| Where | Hazard | Fix | Size |
|---|---|---|---|
| `spice_helper.cc`, `geocal_time.cc:200-256`, `spice_kepler_orbit.cc` (about 41 `*_c` calls), `tle_orbit.cc:96` (`ev2lin_`, Fortran statics) | CSPICE is not thread safe; reached from `Time::et()`, `Time::acs()`, every CI↔CF conversion | One recursive mutex taken around every call and its `spice_error_check` | M |
| `spice_helper.h:138-139` `pid`, `kernel_list`; `spice_helper.cc:155` `short_path()`; `spice_helper.h:225-227` planet constant cache | Fork detection, kernel reload, lazy fill | Under the SPICE lock | S (with the above) |
| `planet_coordinate.h:49` `static std::map h_map` | Filled on demand | Under the SPICE lock, or call_once per body | S |
| `ogr_coordinate.h:157-160` `init_naif_done` + 3 maps | Lazy fill | `static const` built by a lambda | S |
| `geotiff_file.cc:182-241` (3×), `rsm_adjustable_parameter_a.cc:170`, `rsm_direct_covariance_a.cc:205`, `serialize_all_instances.cc:7-8` | `static bool filled_in` + `static vector` | `static const auto x = []{...}();` | S |
| `geocal_gdal.cc:256` `GdalRegister::gdal_register` `static bool registered` | Racy first registration | Function-local static initializer or `call_once` | S |
| `iterative_morphological_dilation.h:108` `static RandType rand_gen` | Shared random state | Member | S |
| `context_sqrt_decode_image.h:34` `data_value`, `tle_orbit.h:59` `geophs` | Non const but never written after init | Make `const` (`geophs` is passed to `ev2lin_` as `double*`; copy or `const_cast`) | S |
| `vicar_file.h:343` `instance` counter | Counter | `std::atomic<int>` (VICAR serial anyway) | S |
| `geocal_rpc.h:203`, `ground_coordinate.h:294`, `geocal_time.h:256,263`, `eci_tod_burl.h:70`, `argus_orbit.h:114`, `resampler.h:197` | Global settings | Set before threads; document | S |
| `msp.h:180-183` | MSP statics | Leave serial (MSP, JPL only) | — |
| `ThreadPool` nested use (`geocal_thread_pool.h:84`) | Throws | Run an inner `parallel_row_blocks` serially inside a task (evaluation §4) | S |

## 3. Lazy caches on the read only path (shared orbit/camera/IGC)

Same list as the evaluation's §3.3; all still there:

| Class | Where | Size |
|---|---|---|
| `OrbitQuaternionList` | `orbit_quaternion_list.h:177` mutable map, filled in `check_lazy_evaluation` | M (real crash risk) |
| `QuaternionOrbitData` | `orbit.h:546-553` CI cache (7 members) | M |
| `CombineOrbit` | `combine_orbit.h:47-48` index and orbit hint | S |
| `Ipi` | `ipi.h:240` `last_time` starting guess (results depend on call order) | S–M |
| `CameraRadialDistortion`, `SensrbCamera` | `camera_radial_distortion.h:106-108` (corrected: recomputed into the members on **every** call, a wrong answer race; found by a6), `sensrb_camera.h:176-178` (dead) | S |
| `TleOrbit` | `tle_orbit.h:61-63` | S |
| `MapInfo` | `map_info.h:312` resolution | S |
| `OrbitOffsetCorrection` | `orbit_correction.h:48-49` | S |
| `GlasGfmCamera` | `glas_gfm_camera.cc:86,254-259,392-394` | M |
| `DemMapInfo` | `dem_map_info.h:180` (set by the user) | S (check) |
| `MspiGimbal`, `AirMspiOrbit` | `mspi_gimbal.h`, `air_mspi_orbit.h:137-139` | M (rifle only) |

## 4. Heavy stateful objects (one per thread, or the tile store of §3.7)

Unchanged from §3.4: `TiledFile` (`tiled_file.h:249,806,808`), `RasterMultifile` (`raster_multifile.h:291-296`),
`CalcRaster`/`CalcRasterMultiBand` (`calc_raster.h:58,133-138`, `calc_raster_multi_band.h:39,93-94`),
`IgcMapProjected` (`igc_map_projected.h:45`), `IpiImageGroundConnection` (`:219`), `IgcCollection*`, the matchers
(`dem_match.h` 12, `lsm_matcher.h` 6, `ccorr_matcher.h`, `phase_correlation_matcher.h`), `DoughnutAverage`,
`IterativeMorphologicalDilation`, `RefractionMsp`, `GdalRasterImage` (`raster_band_`), `OgrCoordinate*`,
`VicarFile`/`IbisFile`/`HdfFile`/MSP (serial). `VicarTiledFile::last_max_index` (`vicar_tiled_file.h:141`).

## 5. Prerequisites the plan names

| Prerequisite | Status |
|---|---|
| Phase 1 item 10 "Thread safety:" comments | 47 in about 25 files. Not yet checked line by line for accuracy (Phase 8 step 1). |
| Per thread archive base directory instead of `DirChange` | **Done** (`thread_local archive_base_dir`). |
| pocketfft | **Done** (Phase 7a.2). |
| Boost.Geometry R-tree | **Done** (Phase 2). |
| TSan build | **Possible, not yet set up.** The pixi env has `libtsan.so` (gcc) and `libclang_rt.tsan*` (clang 22). `--enable-sanitizers=thread` passes the flags through (`config/m4_local/geocal_checks.m4`), but: the preload loop knows only `address:asan` and `undefined:ubsan` (add `thread:tsan`), `common.am` has no `TSAN_OPTIONS` or suppression file, and the third-party libraries aren't instrumented (expect reports from GDAL/HDF5/blitz internals to suppress). TSan can't be combined with ASan, so it is its own build directory. Size S–M. |

## 6. Order of work (my view)

1. TSan build directory and `script/tsan.supp`, plus a C++ test that runs separate objects in pool threads, so
   every later step has a check (S–M).
2. Process wide state (§2), SPICE lock first (M overall).
3. Lazy caches on the read only path (§3), with tests that share one orbit/camera/IGC between threads (about a
   week).
4. The opt-in marking (evaluation §3.6) and the nested pool rule.
5. The tile store for `TiledFile`/`RasterMultifile`/`CalcRaster` (§3.7, the largest piece).
6. Per algorithm: the clone per thread helper (now unblocked), then the first threaded algorithm (tie point
   collection or `Resampler::map_values`), then others as profiling says.
7. Rewrite evaluation §3.5 for nanobind (GIL, trampolines, free-threaded python as a later option).
