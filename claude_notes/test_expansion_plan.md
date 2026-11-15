# Test expansion plan (Phase T)

**Date:** 2026-11-08. Coverage measured on frenchpeas (no MSP, ISIS or JPL `/raid` data).
**Status:** **Complete** (2026-11-10). All steps T0–T7 are done: the T2 decisions (2026-11-09) are in
`test_expansion_triage.md` §5, the frenchpeas measurement is §3.10 and §4.1, and the rifle measurement is §3.11 and
§4.2. Every §4 target is met on rifle, or met with an exception the maintainer accepted (§8). Tags: `phaseT-tests`
(frenchpeas, before T2), `phaseT-tests-rc2` (after T2 and T6, before the rifle run) and `phaseT-tests-rc3` (final,
after the rifle run). Tags are never moved; a later revision gets the next `-rcN`. Work was split among subagents
in worktrees (§10); their per-round notes are `test_expansion_notes.md`.
**Where it fits:** Phase T comes before Phase 0 of `cpp_modernization_and_library_plan.md` (§5 there), and before
anything else in that plan.

**Goal:** test the bulk of geocal's code, all the major functionality, before the modernization starts, so that when
a later phase, a dependency update or an environment update breaks something, a test fails. 100% coverage isn't the
aim.

## 1. Summary

Coverage today (line coverage, distinct executable lines; §3.1 says how it was measured):

| What | Before (2026-11-08) | After T3–T5 (2026-11-09, §3.10) | Target (§4) |
|---|---|---|---|
| C++ library (`lib/`, `swig_rules/lib/`), by the C++ tests alone | **57%** (19,158 of 33,481 lines) | **88.2%** (31,265 of 35,442) | ≥ 80% |
| C++ library, C++ and Python tests together | **62%** (20,835 lines) | **90.1%** (31,932) | ≥ 85% |
| Classes whose `serialize` is run by a C++ test | **61%** (174 of 284) | **242 of 284** (the rest abstract or need data) | all, apart from abstract bases |
| Python package `geocal` (vendored `docopt.py` excluded) | **59%** (4,571 of 7,720 statements); 66% without the ISIS/MSP/Mars modules that need software frenchpeas lacks | **82.1%** (6,350 of 7,734) | ≥ 80% |
| Python bindings: wrapped C++ methods called from Python | **14%** (496 of 3,573); 79 of 396 classes ever constructed from Python | **69.1%** (2,470 of 3,573); 361 of 392 constructed | every class at least constructed, printed and pickled; ≥ 50% of methods |
| Command-line programs in `python/bin` run by some test | **11 of 49** | all 49 at least compile, 43 run `--help` | all at least start (`--help`); production programs have a real run |

On rifle (2026-11-10, §3.11; with MSP, MSPI-Shared and the JPL data): C++ tests alone **88.9%** (31,957 of 35,936
lines), C++ and Python together **91.8%** (32,976), Python package **86.5%** (6,696 of 7,742 statements), 2,524 of
4,293 wrapped methods called (58.8%; the count includes the MSP and MSPI wrappers, so it isn't comparable with
frenchpeas), 378 of 393 classes constructed, 259 of 285 serializable classes run by a C++ test, 47 of 47 programs
named in a test.

The rest of this section is the plan as written before the work; §3.10, §3.11 and §4.1 have the result.

What it takes, roughly: tests that run about 7,600 more C++ lines and 1,600 more Python statements, plus generic
smoke tests for about 300 Python classes and 38 programs. That's about 200–300 new C++ test cases and 100–150 Python
tests, **about 16–26 working sessions** (§7). It is the biggest step in the plan by volume, but it is mechanical,
splits cleanly by area (so sessions can run in parallel), and can stop at any checkpoint with the gain kept.

The gaps are spread out, not concentrated in a few untested classes. Only 40 C++ files are completely untested
(1,500 lines). Most of the uncovered code is the untested half of classes that do have tests: files under 50%
coverage hold 10,500 lines, and files at 50–80% another 14,500.

The measurement itself found two bugs (§3.9): an out-of-bounds index in `VicarTiledFile::read_tile` that aborts
every VICAR test in an unoptimized build, and a broken `vicarb` for installs outside the pixi env.

## 2. Why before everything else

* **The later phases change code across the whole library, and the tests are the only check.** Phase 1 (cleanup),
  Phase 3 (GSL → Eigen), Phase 4 (types in serialization), Phase 5 (`std::shared_ptr` everywhere) and Phase 6 (SWIG →
  nanobind) each touch hundreds of files. A change in code no test runs passes silently.
* **During Phases 5–6 the Python tests can't run** (the bindings are broken until nanobind is in), so the C++ tests
  alone must cover the C++ library. That's why the main C++ target counts the C++ tests alone.
* **Phase 6 replaces the whole Python binding layer**, and today only 14% of the wrapped methods are called from a
  Python test. The Python tests written now, through SWIG, are what nanobind has to pass.
* **The skeleton's lesson** (main plan §0.3): the serious bugs were in code the tests only ran on the happy path, and
  converting code doesn't find its bugs. The skeleton raised its coverage from 52% to 82% in its phase ST before
  converting anything; geocal starts at about the same place (57%).
* **It also answers "will we know if an update breaks something"**: dependency or environment updates (for example
  `make update-env`) are only as safe as the tests run after them.

## 3. Measured coverage (2026-11-08, frenchpeas)

### 3.1 How it was measured

A separate coverage build (`/data2/smythdata/geocal-build/build-coverage`, 11 GB, deletable; recipe in Appendix A),
using the `build-pixi` env, compiled `-O0 -g --coverage` and installed to its own prefix. Steps: C++ tests
(`geocal_test_all`), then the Python suite (`pytest -n 10`, with `pytest-cov`), each measured with gcovr 8.8, then
merged. Build: 11 min (`make -j 12`); C++ tests: 20 min at `-O0` (40 s in the normal build); Python tests: 6 min.

Line coverage is counted over **distinct executable lines**. gcovr's own total counts a line once per template
instantiation (82,513 "lines"), which gives similar percentages (58.9% and 64.4%) but a misleading size. Function
coverage: 71% (C++ tests), 77% (both). Branch coverage (28%/30%) is dominated by compiler-generated exception edges
and isn't a useful target.

The numbers are a lower bound for rifle: frenchpeas has no MSP build, no ISIS, no Mars SPICE kernels and no `/raid`
data, so tests needing those skip (118 Python tests; the C++ tests return early without data). The rifle
measurement is §3.11.

### 3.2 C++ library by area

| Area | Files (.cc and .h with code) | Files at 0% | Lines | C++ tests alone | C++ + Python |
|---|---|---|---|---|---|
| `lib/GeoCalCore/Support` | 53 | 7 | 2,635 | 71.5% | 73.8% |
| `lib/GeoCalCore/Interface` | 96 | 4 | 7,139 | 60.8% | 65.5% |
| `lib/GeoCalCore/Implementation` | 218 | 17 | 17,206 | 55.8% | 62.1% |
| `lib/CartLab` | 52 | 4 | 4,368 | 52.7% | 54.7% |
| `lib/Mspi` | 30 | 4 | 1,741 | 50.8% | 50.8% |
| `lib/Oco3` | 2 | 0 | 13 | 69.2% | 69.2% |
| `swig_rules/lib` | 9 | 4 | 379 | 36.1% | 64.6% |
| **Total** | **460** | **40** | **33,481** | **57.2%** | **62.2%** |

`lib/Msp` isn't built on frenchpeas. Lines by how well their file is covered (C++ tests alone): 1,506 in files at
0%, 10,457 in files under 50%, 14,538 at 50–80%, 6,980 at 80% or more.

### 3.3 Largest C++ gaps

Files with the most uncovered lines (C++ tests alone; full list from `script/coverage.sh` once T1 adds it):

| Uncovered / lines | Covered | File |
|---|---|---|
| 368 / 567 | 35% | `lib/CartLab/vicar_lite_file.h` |
| 286 / 541 | 47% | `lib/GeoCalCore/Implementation/rsm.cc` |
| 269 / 429 | 37% | `lib/GeoCalCore/Implementation/gdal_raster_image.cc` |
| 253 / 529 | 52% | `lib/CartLab/vicar_file.cc` (low partly because of the §3.9 abort) |
| 243 / 316 | 23% | `lib/GeoCalCore/Implementation/orbit_offset_correction.cc` |
| 233 / 550 | 58% | `lib/GeoCalCore/Implementation/orbit_des.cc` |
| 219 / 318 | 31% | `lib/CartLab/cart_lab_multifile.cc` |
| 210 / 544 | 61% | `lib/GeoCalCore/Implementation/rsm_grid.cc` |
| 207 / 207 | 0% | `lib/Mspi/air_mspi_igc_collection.cc` |
| 204 / 290 | 30% | `lib/GeoCalCore/Implementation/igc_rolling_shutter.cc` |
| 195 / 271 | 28% | `lib/GeoCalCore/Interface/image_ground_connection.cc` |
| 187 / 437 | 57% | `lib/GeoCalCore/Implementation/geocal_gdal.cc` |
| 186 / 403 | 54% | `lib/GeoCalCore/Implementation/spice_helper.cc` |
| 182 / 289 | 37% | `lib/GeoCalCore/Interface/rpc_image.cc` |
| 160 / 348 | 54% | `lib/GeoCalCore/Implementation/rsm_rational_polynomial.cc` |
| 155 / 189 | 18% | `lib/GeoCalCore/Implementation/rsm_direct_covariance_a.cc` |
| 145 / 335 | 57% | `lib/GeoCalCore/Interface/ipi.cc` |
| 144 / 287 | 50% | `lib/GeoCalCore/Implementation/rsm_indirect_covariance_b.cc` |
| 141 / 260 | 46% | `lib/GeoCalCore/Implementation/rsm_multi_section.cc` |
| 138 / 247 | 44% | `lib/GeoCalCore/Interface/raster_image.cc` |
| 137 / 227 | 40% | `lib/GeoCalCore/Interface/image_ground_connection.h` |
| 125 / 149 | 16% | `lib/GeoCalCore/Interface/tie_point.cc` |
| 122 / 345 | 65% | `lib/GeoCalCore/Support/auto_derivative.h` |
| 118 / 156 | 24% | `lib/GeoCalCore/Implementation/glas_gfm_camera.h` |
| 116 / 116 | 0% | `lib/GeoCalCore/Interface/forstner_feature_detector.cc` |
| 112 / 213 | 47% | `lib/GeoCalCore/Support/array_ad.h` |
| 105 / 105 | 0% | `swig_rules/lib/python_lib_init.h` (run only from Python) |
| 104 / 205 | 49% | `lib/GeoCalCore/Implementation/quaternion_camera.h` |
| 82 / 88 | 7% | `lib/GeoCalCore/Interface/raster_image_multi_band.cc` |

Files at 0% with the C++ tests alone (40; with Python, 33). Some only lack data on frenchpeas (AirMSPI, Landsat 7):
`air_mspi_igc_collection.cc`, `forstner_feature_detector.cc`, `python_lib_init.h`, `landsat7_global.cc`,
`orbit_piecewise_correction.cc`, `ray_caster_resampler.cc`, `air_mspi_igc.cc`,
`camera_radial_distortion_and_transform.cc`, `spice_kepler_orbit.cc`, `air_mspi_l1b1.cc`, `image_mask_image.{cc,h}`,
`map_info_image_ground_connection.h`, `pyramid_image_matcher.cc`, `ground_mask_image.cc`, `worldview2_cloudmask.cc`,
`swig_to_python.h`, `scale_image.cc`, `air_mspi_time_table.cc`, `orbit_time_shift.cc`, `swig_type_mapper.h`,
`apply_mask.h`, `paint_class.cc`, `igc_collection.cc`, `tiled_file.cc`, `landsat7_panchromatic.cc`, `spice_dem.cc`,
`raster_image_tiled_file.cc`, `python_ref_ptr_cleanup.h`, `geocal_fftw.h`, `functor.cc`, `sdp_helper.h`,
`mola_dem_file.cc`, `image_to_image_match.cc`, `image_matcher.cc`, `vfunctor_with_derivative.cc`,
`generic_object_map.cc`, `generic_object.cc`, `dfunctor_with_derivative.cc`, `dem_to_raster.cc`.

### 3.4 Serialization

284 classes have `serialize`/`save`/`load` code in `libgeocal`; the C++ tests run it for 174. Phases 4 and 5 change
this code for every class, and the golden archives (main plan Phase 0 step 5) only check the classes they contain.
Not run by any C++ test (110; some are abstract bases whose code runs only through a derived class):
`AirMspiIgc`, `AirMspiIgcCollection`, `AirMspiL1b1`, `AirMspiL1b1File`, `AirMspiTimeTable`, `ArrayAd<double,2..4>`,
`ArrayRasterImage`, `AveragedImageGroundConnection`, `Camera`, `CameraRadialDistortionAndTransform`,
`Cartesian{Fixed,Inertial}LookVectorWithDerivative`, `ConstantSpacingFrameletTimeTable`, `CopernicusDem` (and its
data classes), `DFunctorWithDerivative`, `Datum`, `DcsLookVector[WithDerivative]`, `Dem`, `DemTiledFile`,
`DemToRaster`, `DidDatum`, `EciTod`, `EciTodBurl`, `FeatureDetector`, `ForstnerFeatureDetector`, `FrameCoordinate`,
`Functor<...>`, `GdalTrexDem`, `GenericObject`, `GenericObjectMap`, `Geodetic360`, `Geodetic360Converter`,
`GeodeticRadian2piConverter`, `GeometricModelImage`, `GroundMask`, `GroundMaskImage`, `HdfOrbit<...>` (3),
`IgcCollection`, `IgcMapProjected`, `IgcMapProjectedBase`, `IgcMapProjectedMultiBand`, `IgcRollingShutter`,
`ImageCoordinateWithDerivative`, `ImageGroundConnectionCopy`, `ImageMask`, `ImageMaskAveraged`, `ImageMatcher`,
`ImageToImageMatch`, `Landsat7Global`, `Landsat7Panchromatic`, `LnLookVector[WithDerivative]`,
`MemoryRasterImageFloat`, `MolaDemFile`, `NoVelocityAberration`, `OffsetImageGroundConnection`, `OffsetImageMask`,
`OrbitArray<...>` (3), `OrbitCorrection`, `OrbitData`, `OrbitOffsetCorrection`, `OrbitPiecewiseCorrection`,
`OrbitTimeShift`, `PaintClass`, `PlanetSimpleDem`, `PyramidImageMatcher`, `RasterImageMultiBand`,
`RasterImageTiledFile`, `RasterMultifile`, `RayCasterResampler`, `RsmDirectCovariance`, `RsmDirectCovarianceA`,
`ScLookVectorWithDerivative`, `ScaleImage`, `ScaleImageGroundConnection`, `ScaleImageMultiBand`, `SpiceDem`,
`SpiceKeplerOrbit`, `SrtmDem` (and data classes), `SubRasterImage`, `SubRasterImageMultiBand`,
`SurfaceImageToImageMatch`, `TiledFile<float,2>`, `TiledFile<int,2>`, `TiledFileBase<2>`, `TimeTable`, `TrexDem`
(and data classes), `VFunctorWithDerivative`, `VelocityAberrationFirstOrder`, `VicarCartLabMultifile[Setup]`,
`VicarImageCoordinate`, `WithParameter`, `WithParameterShare`, `WorldView2CloudMask`.

### 3.5 Python package

`geocal` (73 modules, `docopt.py` excluded as vendored): 59.2%. Statements by module coverage: 2,181 in modules at
80% or more, 2,448 at 50–80%, 3,091 under 50%. The ISIS, MSP and Mars modules (`isis_to_igc`, `mars_igc`, `igc_msp`,
`isis_support`, `spice_camera`, `isis_igc`, `mars_rsm`: 1,164 statements, 19% covered) need software or data
frenchpeas doesn't have; without them the package is at 66%.

Largest gaps outside those: `tie_point_collect.py` (245 of 430 missed), `glas_gfm.py` (155 of 284),
`tie_point_extension.py` (148 of 228), `dem_generate.py` (100 of 254), `local_target.py` (95 of 214),
`shape_file.py` (91 of 146), `job_database.py` (87 of 113), `spot_reflectance.py` (80 of 98), `air_mspi_igc.py`
(74 of 99), `image_ground_connection.py` (67 of 117), `geocal_nitf_des.py` (57 of 241), `world_view2_reflectance.py`
(53 of 203), `warp_image.py` (50 of 63), `job_handle.py` (45 of 69).

### 3.6 Python bindings

Measured from the coverage of the SWIG wrappers during the Python run, leaving out SWIG's own plumbing (the
`SwigPyIterator` functions every module repeats, destructors, `__str__`/pickling glue):

* 3,573 wrapped methods and functions; 496 (14%) are called by a Python test;
* 396 classes have a Python constructor; 79 (20%) are constructed in a test (objects also arrive through
  unpickling and factory functions, so more classes are used than that);
* of 226 modules, 137 have none of their own methods called (a module's classes may still be used through
  inherited methods: `Geodetic`'s accessors live in `ground_coordinate`).

The Python tests mostly exercise the bindings through the higher-level Python code. That's realistic use, but it
leaves most of the API that Phase 6 has to reproduce unchecked.

### 3.7 Command-line programs

Of the 49 programs in `python/bin` (VICAR `.pdf` procedure files not counted), 11 are named in a test
(`dem_generate`, `gdal_to_nitf`, `nitf_to_vicar`, `pan_sharpen`, `sba`, `shelve_dem`, `shelve_dir`, `shelve_igccol`,
`shelve_image`, `tp_collect`, `write_image`). `boost_nitf_rsm` is run by the C++ test `rsm_nitf_test` (CLAUDE.md
gotcha 3). Never run: `abachd`, `airmspi_dem`, `boost_nitf_glas_gfm`, `boost_spice_kernel_list`,
`convert_reflectance`, `create_kernel_json`, `doughnut_diff`, `findepend.py`, `gdal_to_erdas`, `gen_geneplot_cmd.py`,
`gtproj2`, `height_to_color`, `igc_project`, `igc_raycast_project`, `igc_to_rpc`, `job_database_check_and_run`,
`mars_generate_rsm`, `mars_import_vicar`, `mars_nest`, `msp_check`, `nitfinfo`, `pan_to_ms_igc`,
`pomm_generate_model`, `rpcorrsmfwd`, `rsm_improve`, `rsm_project`, `rsm_tiepoint`, `sample_vicar_python`,
`shelve_airmspi_igc`, `shelve_job_run`, `shelve_show`, `srtm_90m_create_ocean_tile`, `surface_image_project`,
`tiepoint_to_error`, `tp_show`, `tpcol_to_table`, `usgs_create_ocean_tile`.

### 3.8 Tests that don't run

Python, frenchpeas: 217 passed, 118 skipped. Skip reasons: no MSP build (30), ISIS not installed (19), Mars SPICE
kernels (12), SampleRsm test data (6), `--run-matlab` (4), other missing data (about 12), and **21 unconditional
skips plus about 8 marked "doesn't currently work" or "needs updating"**. The last group is broken or abandoned
tests, which T2 decides on (fix or delete). 27 `pytest.mark.skip` marks in total.

The C++ tests that lack data return early and count as passed, so they don't show up as skips. That's the same
pattern as `rsm_nitf_test` (CLAUDE.md gotcha 3). The rifle measurement (§3.11) shows what they cover.

### 3.9 Found while measuring

1. **Bug: `VicarTiledFile::read_tile` indexes one past the end** (`lib/CartLab/vicar_tiled_file.h:94` and `:100`):
   `std::copy(&buf[Min_index[1]], &buf[Max_index[1]], Res)` with `Max_index[1] == buf.size()` when a tile reaches
   the end of a line. Undefined behavior; harmless in optimized builds (the pointer is only used as the end of the
   copy), but gcc 15's libstdc++ turns on `_GLIBCXX_ASSERTIONS` in unoptimized (`-O0`) builds, so it aborts. That
   failed 10 C++ tests (`vicar_dem`, `vicar_raster_image`, `vicar_tiled_file`, `datum_geoid96`) and crashed a pytest
   worker (`vicar_interface_test.py::test_vicar_to_numpy`). The main plan's Phase 0 step 4 adds
   `-D_GLIBCXX_ASSERTIONS` to debug builds, which would hit it too. Fix: `buf.data() + Min_index[1]` and
   `buf.data() + Max_index[1]`. No other instance of the pattern in `lib/`.
2. **Bug: `vicarb` is broken for installs outside the env** (`script/vicarb.in`). It sources the env's top-level
   `setup_afids_env.csh`, which does nothing when `CONDA_PREFIX` is set (as it always is in the pixi env), so `V2TOP`
   is never set and every `vicarb` call fails with `V2TOP: Undefined variable`. The env's own `vicarb` sources
   `etc/afids/setup_afids_env.csh`, which works. Normal installs (prefix = env) aren't affected. Found because the
   coverage build installs to its own prefix, which put this `vicarb` first on the `PATH` and failed 20 Python tests.
3. **Bug: `VicarArgument::arg` and the IBIS column read/write index element 0 of an empty vector**
   (`lib/CartLab/vicar_argument.h`, `ibis_file.{h,cc}`), when an optional VICAR keyword isn't given or an IBIS
   file has no rows. Aborts at `-O0` like item 1; found from the 5 `picmtch5` Python tests failing in the coverage
   build (after T0 fixed item 2, which had hidden them). Fixed 2026-11-08 (`data()`), with `ibis/zero_rows`.
4. **The coverage rules in `common.am` don't work**: `AX_CODE_COVERAGE` (`--enable-code-coverage`) uses lcov, which
   isn't in the env, and the system lcov 1.14 can't read gcc 15 data. Replaced by gcovr in T1.
5. **Coverage and library search paths**: conda's link flags (`--disable-new-dtags`, `-rpath $CONDA_PREFIX/lib`)
   make the build's programs load the *installed* `libgeocal` from the env (main plan §6.1), so a coverage run
   silently records nothing for the library. The recipe links with `-Wl,--enable-new-dtags` and sets
   `LD_LIBRARY_PATH` for the C++ tests only. The Python run must not set `LD_LIBRARY_PATH`: it breaks `vicarb` (the
   same `V2TOP` failure); the installed `_swig_wrap.so` already finds the coverage library first.

### 3.10 After T3–T5 (T7, 2026-11-09, frenchpeas)

`make coverage` on `develop_2_0` at 746c4d66 (all Phase T branches merged). Same method as §3.1. Coverage build
times: C++ tests 20 min at `-O0`, Python tests 31 min at `-O0` (`-n 10`).

| Area | Files | Files at 0% | Lines | C++ tests alone | C++ + Python | Before (C++ alone) |
|---|---|---|---|---|---|---|
| `lib/GeoCalCore/Support` | 54 | 4 | 3,065 | 93.8% | 94.9% | 71.5% |
| `lib/GeoCalCore/Interface` | 96 | 1 | 7,158 | 93.1% | 94.7% | 60.8% |
| `lib/GeoCalCore/Implementation` | 227 | 4 | 18,692 | 90.3% | 91.7% | 55.8% |
| `lib/CartLab` | 52 | 2 | 4,394 | 81.4% | 82.3% | 52.7% |
| `lib/Mspi` | 30 | 4 | 1,741 | 63.5% | 66.6% | 50.8% |
| `lib/Oco3` | 2 | 0 | 13 | 69.2% | 76.9% | 69.2% |
| `swig_rules/lib` | 9 | 4 | 379 | 38.5% | 82.8% | 36.1% |
| **Total** | **470** | **19** | **35,442** | **88.2%** | **90.1%** | 57.2% |

(The line total grew by about 2,000 because tests now compile code that wasn't built before, such as
`rsm_rational_polynomial`, and files whose `HAVE_` guards were missing `geocal_config.h`.) Lines by file coverage, C++
tests alone: 725 in files at 0%, 1,001 under 50%, 3,858 at 50–80%, 29,858 at 80% or more.

The 19 files at 0% (C++ tests alone): AirMSPI (`air_mspi_igc{,_collection}.cc`, `air_mspi_l1b1.cc`,
`air_mspi_time_table.cc`; need MSPI-Shared), Landsat 7 (`landsat7_global.cc`, `landsat7_panchromatic.cc`; need the
mosaic), `mola_dem_file.cc`, `spice_dem.cc` (Mars data), `sdp_helper.h` (SDP toolkit), the four Python-only
`swig_rules/lib` headers, and six files whose only code is serialization of abstract bases (`tiled_file.cc`,
`functor.cc`, `{d,v}functor_with_derivative.cc`, `image_matcher.cc`, `raster_image_tiled_file.cc`).

Serialization: 242 of 284 classes run by a C++ test. The 42 not run are abstract bases (`Camera`, `Dem`, `Datum`,
`OrbitData`, `TimeTable`, `GenericObject`, the functors, `TiledFile*`, ...) and classes that need data frenchpeas
lacks (AirMSPI, Landsat 7, SRTM, TREX, Copernicus, MOLA, SPICE DEMs, `DidDatum`). Their table entries exist
(`serialize_all_instances_*.cc`) and run where the data is.

Python package `geocal`: 82.1%. Bindings: 2,470 of 3,573 wrapped methods called (69.1%), 361 of 392 classes with a
Python constructor constructed (the rest have protected constructors or need data; listed in
`swig_smoke_table.py`), 16 of 209 modules with none of their own methods called (functors and GSL wrappers that can't
be called from Python, and the data-dependent DEM and AirMSPI modules). Programs: `programs_help_test.py` runs
`--help` for 43 programs and compiles the other 6 (VICAR/TAE tasks and `gen_geneplot_cmd.py`, which reads a file on
import); `tiepoint_to_error` is Python 2 code, an xfail until T2 decides.

**Test suites** (normal build, frenchpeas; the Phase 0 baseline):

| Suite | Before | After |
|---|---|---|
| C++ (`geocal_test_all`) | 40 s | 1,239 cases (31 expected failures, 1 skipped), about 1 min 31 s |
| Python (`pytest -n 10 tests`) | 217 passed, 118 skipped | 2,020 passed, 349 skipped, 21 xfailed, 2 min 48 s (after the target 8 work) |

The slowest C++ cases are the RSM fixture ones (1–4 s each); the slowest Python file is `dem_generate_test.py`
(about 50 s, a shared fixture).

### 3.11 Rifle (T1, T7, 2026-11-10)

`make coverage` on `develop_2_0` plus the uncommitted changes of that day (the fixes below). Coverage build at
`/ldata/smyth/geocal-build/build-coverage`, configured with MSP and MSPI-Shared (`/home/smyth/Local/MSPI-Shared/install`,
rebuilt against the env on 2026-11-09); the env is on the committed lock (gcc 15.2). Same method as §3.1. Times at
`-O0`: C++ tests about 45 min (with MSP, MSPI-Shared and the RSM cases), Python tests about 53 min at `-n 20`.

| Area | Files | Files at 0% | Lines | C++ tests alone | C++ + Python | frenchpeas (C++ alone, §3.10) |
|---|---|---|---|---|---|---|
| `lib/GeoCalCore/Support` | 54 | 3 | 3,065 | 94.5% | 95.6% | 93.8% |
| `lib/GeoCalCore/Interface` | 96 | 1 | 7,162 | 93.1% | 94.7% | 93.1% |
| `lib/GeoCalCore/Implementation` | 227 | 2 | 18,787 | 90.7% | 92.5% | 90.3% |
| `lib/CartLab` | 50 | 0 | 4,375 | 86.0% | 88.9% | 81.4% |
| `lib/Mspi` | 30 | 0 | 1,774 | 80.9% | 82.6% | 63.5% |
| `lib/Msp` | 2 | 2 | 381 | 0.0% | 52.0% | not built |
| `lib/Oco3` | 2 | 0 | 13 | 69.2% | 76.9% | 69.2% |
| `swig_rules/lib` | 9 | 4 | 379 | 38.5% | 82.8% | 38.5% |
| **Total** | **470** | **12** | **35,936** | **88.9%** (31,957) | **91.8%** (32,976) | 88.2% |

(frenchpeas: 90.1% with Python.) Lines by file coverage, C++ tests alone: 591 in files at 0%, 764 under 50%, 3,896 at
50–80%, 30,685 at 80% or more.

The 12 files at 0% (C++ tests alone): `lib/Msp/msp.{cc,h}` (only Python uses the MSP wrapper; 51% and 62% with Python),
the four Python-only `swig_rules/lib` headers, `spice_dem.cc` (needs Dawn data not on rifle), `sdp_helper.h`, and the
serialization-only files of abstract bases (`functor.cc`, `vfunctor_with_derivative.cc`,
`dfunctor_with_derivative.cc`, `image_matcher.cc`). The AirMSPI `.cc` files are no longer at 0%
(`air_mspi_igc_collection.cc` 57%, `air_mspi_l1b1.cc` 69%).

Files over 50 lines below 50% (C++ tests alone): `lib/Msp/msp.cc` (51% with Python), `swig_rules/lib/python_lib_init.h`
(60% with Python), `lib/Mspi/air_mspi_igc_collection.h` (35%; 38% with Python), `lib/CartLab/trex_dem.h` (14%; 61%
with Python), `lib/CartLab/trex_dem.cc` (34%; 78% with Python).

Serialization: 285 classes compiled, 259 run by a C++ test. Not run: abstract bases (`Camera`, `Datum`, `Dem`,
`DFunctorWithDerivative`, `VFunctorWithDerivative`, the `Functor` instantiations, `FeatureDetector`, `GenericObject`,
`GroundMask`, `IgcCollection`, `ImageMatcher`, `OrbitData`, `RasterImageMultiBand`, `RasterMultifile`, `TimeTable`,
`TiledFile<int,2>`, `DemTiledFile`) and data classes whose table entries need data not found where the C++ table
looks (`TrexDem`, `TrexDemData`, `TrexLwmData`, `GdalTrexDem`, `GdalTrexDemData`, `CopernicusLwmData`, `DidDatum`,
`SpiceDem`).

Python package `geocal`: 86.5% (6,696 of 7,742 statements), against 82.1% on frenchpeas. The largest gaps now are the
ISIS modules: `isis_to_igc.py` 11%, `isis_support.py` 42%, `isis_igc.py` 33%, `mars_rsm.py` 19%, `spice_igc.py` 27%;
`igc_msp.py` is at 70%. Bindings: 2,524 of 4,293 wrapped methods called (58.8%; the count includes the MSP and MSPI
wrappers, which frenchpeas doesn't build, so it isn't comparable with frenchpeas' 2,470 of 3,573), 378 of 393 classes
with a Python constructor constructed, 10 of 210 modules with none of their own methods called. Programs: 47 of 47 in
`python/bin` named in a test.

**Test suites** (normal build, `/ldata/smyth/geocal-build/build-pixi`, and the coverage build's Python run):

| Suite | Result |
|---|---|
| C++ (`geocal_test_all`) | 32 expected failures only, 1 min 46 s |
| Python (`pytest -n 10 tests`) | 2,217 passed, 274 skipped, 24 xfailed, 0 failed, 4 min 40 s |
| Python in the coverage build (`-n 20`) | 2,230 passed, 1 failed, 260 skipped, 24 xfailed |

The one failure in the coverage build is `rsm_tiepoint_test::test_rsm_tiepoint`, a subprocess timeout at 300 s at
`-O0` with 20 workers; it passes in the normal build.

Programs on rifle (target 7): `mars_generate_rsm` and `pomm_generate_model` pass with `--run-long`; the MSP cases of
`msp_check` pass; `airmspi_dem` still skips (needs 3 AirMSPI files in `/raid3/test_data`, not on rifle).
`mars_generate_rsm_test`'s CTX case expected 300 samples for its subset, but `igc_mro_context` applies only the line
part of a subset (the camera covers the whole CCD), so the output is 5,000 samples; the test is fixed. Target 8: the
MSP xfails were checked on rifle (§4.2).

**Found and fixed on rifle:**

1. **Bug: `MeasuredTimeTable::time` and `time_with_derivative` read one past the end of the time list** at line
   `max_line() + 1` (the end of the allowed range). `OrbitListCache::init` asks for exactly that line, so
   `igc_mex_hrsc` (`mars_igc_test::test_igc_mex_hrsc`) aborted in the `-O0` coverage build (`_GLIBCXX_ASSERTIONS`) and
   crashed a pytest worker. Fixed in `lib/GeoCalCore/Interface/time_table.cc` (use the last interval at the last
   line); test `time_table/measured_time_table_range_ends`; listed in `RELEASE_NOTES_2.0.md`. The new case passes in
   an optimized build even without the fix; the `-O0` build is what catches it.
2. **`python/tests/swig_smoke_table.py`**: the data-dependent DEM entries passed `$ELEV_ROOT` to every class, but each
   has its own directory and environment variable (`TREX_DATA`, `TREX_LWM_DATA`, `AFIDS_COPERNICUS_DEM`,
   `AFIDS_COPERNICUS_LWM`, `LANDSAT7_PANCHROMATIC_15M`; `SrtmLwm` has none). 30 failures on rifle. Each class now uses
   its own variable, falling back to where the data is on rifle (`/bigdata/tllogan30/trex_D4_update`,
   `/bigdata/tllogan30/copernicusDEM`, `/raid25/SRTM_2014_update/srtm_v3_lwm`), and skips with a precise reason
   otherwise. 44 pass on rifle; `Landsat7Panchromatic` skips (15 m panchromatic data not on rifle).
3. **`serialize_all_instances` didn't compile with MSPI-Shared** (never built with it before): `AirMspiL1b1File` has
   neither `operator<<` nor `print()`. Classes without `print` now print a placeholder, and the round trip compares
   size and swath.
4. **`make install` left removed modules in the installed `geocal_swig`** (`paint_class.py` after `PaintClass` was
   removed, f6c06e16); `geocal_swig/__init__.py` imports every `.py` it finds, so `import geocal` failed on rifle (and
   `rsm_nitf/basic_test`, which runs `boost_nitf_rsm`). `swig_rules/swig_rules.am` now has a
   `remove_stale_swig_python` install-data hook. It should also go into cxx-python-skeleton (`swig_rules` is a
   subtree).
5. **`script/coverage.sh` / `geocal.am` (`make coverage`) broke on rifle four ways**: (a) make exports the normal
   build's `CXX`, which configure extended with `-std=gnu++17`, and `AFIDS_COMMON` then fails "Could not find a c++
   compiler" (now stripped); (b) the source was reached through the `/ldata/smyth/geocal-repo` symlink, while gcov
   records physical `/ssdata` paths, so gcovr filtered everything out (now `pwd -P`); (c) the user's
   `LD_LIBRARY_PATH` has `/opt/afids_support/lib`, and the coverage build's RUNPATH (`--enable-new-dtags`) puts it
   ahead of the env, so the old libgeotiff and `libproj.so.19` loaded next to the env's `libproj.so.25` and every
   Python process segfaulted at exit (proj `UnitOfMeasure` destructor); the Python run now unsets `LD_LIBRARY_PATH`;
   (d) the coverage build silently left out MSP and MSPI-Shared; `make coverage` now passes the normal build's
   `--with-msp`/`--with-mspi-shared` through `COVERAGE_CONFIGURE_FLAGS`.
6. **Environment**: gcovr and clang-tools were missing from the rifle env (it predated them) and were added. Rifle's
   `env/Makefile.local` had `PIXI_LOCKED=no`, so adding packages briefly re-solved to gcc 16.2 / geos 3.14.1; the env
   was put back on the lock, and MSPI-Shared was rebuilt to match the env's geos.

Open item: the rifle-only file
`/home/smyth/Local/afids-test-data/AirMSPI_ER2_GRP_ELLIPSOID_20130118_174900Z_CA-Hanford_286F_F01_V005.hdf` (359 MB,
HDF5) is V005 of the Hanford granule that `air_mspi_igc_test` expects at `/raid3/test_data` as V001 (HDF4). It can't be
used as is: `AirMspiIgc` opens it and the view angles are close (zenith 30.008 vs 30.022, azimuth 326.76 vs 326.30),
but GDAL can't parse its HDF-EOS `StructMetadata`, so there is no `MapInfo` and `ground_coordinate` fails.

**Resolved (2026-11-14, rifle).** Cause: its 8 grids make the HDF-EOS 5 structure metadata 37,003 characters, so it
continues from `StructMetadata.0` (32,000, cut mid line) into `StructMetadata.1`. GDAL's HDF5 driver
(`frmts/hdf5/hdf5eosparser.cpp`, 3.11.4 and master) only reads `.0`. `AirMspiIgc` now joins the pieces with h5py and
georeferences UTM grids through `vrt://...?a_srs=...&a_ullr=...` (read only; setting a `MapInfo` on the GDAL dataset
would write a `.aux.xml` next to the data). Checked against GDAL's lat/lon GCPs: within 0.4 m over the whole grid.
`test_hanford_v005` in `air_mspi_igc_test.py` runs on rifle. Same session, in a separate MSPI-Shared build
(`/ldata/smyth/geocal-build/build-mspi-shared`, `--with-msp --with-mspi-shared=/home/smyth/Local/MSPI-Shared/install`,
RUNPATH): `AirMspiL1b1` was off by one line (tile size passed as the first L1B1 line), and the chain test camera
`unit_test_data/mspi/3.mspi_camera_model.config` was half converted to the `X0`/`Y0` format (2024-06, `4de6fa36e`),
which put `AirMspiIgc` round trips 0.4 line off. Both fixed; AirMSPI tests now check values and full image round trips,
and the 5 AirMSPI golden archives are written (`no_orphan_files` allows them in builds without MSPI-Shared).

## 4. Targets (Phase T exit criteria)

Measured on rifle with the coverage build (it has MSP, ISIS and the JPL data). Frenchpeas numbers are recorded too;
tests should run on both where possible (§6).

1. **C++ library, C++ tests alone: ≥ 80% of lines**; every area in §3.2 at ≥ 75%, except areas the maintainer
   accepts as legacy in T2.
2. **C++ library, C++ and Python tests: ≥ 85%.**
3. **No file with more than 50 executable lines below 50%**, unless listed in §8 as an accepted exception, with the
   reason (needs MSP, needs data we can't ship, kept only for reference, ...).
4. **Every serializable class round-trips in a C++ test** (write, read back, compare), apart from abstract bases.
5. **Python package ≥ 80%** of statements.
6. **Python bindings: every wrapped class is constructed (or obtained from a factory), printed and pickled from
   Python**, and at least half of the wrapped methods are called. No module with none of its own functions called.
7. **Every program in `python/bin` at least starts** (`--help`, or its usage message), and each program used in
   production (list from the maintainer, T2) has one real run on small data.
8. **No unconditional skips left**: each is fixed, deleted, or turned into a conditional skip with a reason.
9. **Runtime budgets**: normal build, C++ tests ≤ 2 minutes (40 s now); Python tests ≤ 10 minutes with `-n 10`.
   Slower tests get `long_test`.

### 4.1 Status against the targets (frenchpeas, 2026-11-09)

| # | Target | Result |
|---|---|---|
| 1 | C++ tests alone ≥ 80%, every area ≥ 75% | **Met overall** (88.2%). Areas below 75%: `lib/Mspi` 63.5% (AirMSPI needs MSPI-Shared; T2), `swig_rules/lib` 38.5% (Python-only headers, 82.8% with Python; T2 proposes accepting), `lib/Oco3` (13 lines) |
| 2 | C++ and Python ≥ 85% | **Met** (90.1%) |
| 3 | No file over 50 lines below 50% unless accepted | 8 files left, all proposed in T2 for acceptance: `air_mspi_igc{,_collection}.{h,cc}`, `air_mspi_l1b1.cc`, `landsat7_global.cc`, `trex_dem.{h,cc}`, `python_lib_init.h` |
| 4 | Every serializable class round-trips | **Met on frenchpeas** apart from abstract bases and data-dependent classes (§3.10); 5 classes can't serialize (bugs in §8) |
| 5 | Python package ≥ 80% | **Met** (82.1%) |
| 6 | Every wrapped class constructed, printed, pickled; ≥ 50% of methods; no module untouched | Methods **met** (69.1%). 361 of 392 classes constructed; 31 not (protected constructors, data). Pickling is tested for every class that supports it; some don't, by bug (§8). 16 modules have no method called (functors, GSL wrappers, data) |
| 7 | Every program starts; production programs have a real run | **Met** on frenchpeas (T6, 2026-11-09) except `abachd`; `mars_generate_rsm`, `pomm_generate_model`, `airmspi_dem` and the MSP cases of `msp_check` are conditional, to check on rifle (checked, §4.2) |
| 8 | No unconditional skips | **Met with accepted exceptions**: 12 left, kept by the maintainer (2026-11-09) (triage §2: development scripts and "doesn't currently work"), each with a precise reason. The rest are now conditional: interactive tests use the `manual` marker (`--run-manual`), data tests `skipif(not os.path.exists(...))`, and stale skips were removed (`shape_file_test`, `multiprocess_test`, `simultaneous_bundle_adjustment_test`, ...). MSP-only ones not verifiable here are non-strict xfails; check them on rifle (checked, §4.2) |
| 9 | C++ ≤ 2 min, Python ≤ 10 min | **Met** (1 min 31 s, under 4 min) |

The rifle measurement (with MSP, ISIS, `/raid` and the Mars kernels) is done (§3.11, §4.2). It raised Mspi and
CartLab; the ISIS modules are still the lowest in the Python package.

### 4.2 Status against the targets (rifle, 2026-11-10)

| # | Target | Result |
|---|---|---|
| 1 | C++ tests alone ≥ 80%, every area ≥ 75% | **Met overall** (88.9%). Areas below 75%: `swig_rules/lib` 38.5% (Python-only headers, 82.8% with Python; accepted in T2), `lib/Msp` 0% (the MSP wrapper is used only from Python; 52% with it), `lib/Oco3` (13 lines). `lib/Mspi` is now 80.9% |
| 2 | C++ and Python ≥ 85% | **Met** (91.8%) |
| 3 | No file over 50 lines below 50% unless accepted | 5 files left, all accepted or Python-only: `lib/Msp/msp.cc` and `python_lib_init.h` are run from Python; `air_mspi_igc_collection.h` and `trex_dem.{h,cc}` are data-dependent and accepted in §8 |
| 4 | Every serializable class round-trips | **Met with accepted exceptions** (§8): 259 of 285 run by a C++ test; the rest are abstract bases (excluded by the target) or 8 data classes whose data the C++ table doesn't find (§3.11) |
| 5 | Python package ≥ 80% | **Met** (86.5%) |
| 6 | Every wrapped class constructed, printed, pickled; ≥ 50% of methods; no module untouched | **Met with accepted exceptions** (§8): methods 58.8% (2,524 of 4,293). 378 of 393 classes constructed; 10 of 210 modules have no method called |
| 7 | Every program starts; production programs have a real run | **Met on rifle** for `mars_generate_rsm`, `pomm_generate_model` and the MSP cases of `msp_check`; `airmspi_dem` still needs 3 AirMSPI files not on rifle; `abachd` as before |
| 8 | No unconditional skips | The MSP non-strict xfails are resolved: `test_rsm_grid_with_msp` and `test_rsm_rp_cgrid_with_msp` pass with MSP, so their xfails were removed (`test_rsm_grid_with_msp` had no assertion; one was added, MSP agrees to about 0.2 pixel, checked at 0.5). `test_rsm_ms_rp_with_msp` ("Model needs to be a RasterGM model"), `test_rsm_sample_file_e` (`AttributeError` in pynitf `nitf_field`) and `geocal_nitf_snip_test::test_snip_create` (pynitf no longer has `register_des_class`) really fail, and are now strict xfails with the actual error |
| 9 | C++ ≤ 2 min, Python ≤ 10 min | **Met** (C++ 1 min 46 s; Python 4 min 40 s at `-n 10`) |

## 5. Steps

Each step ends with `make check` and the Python tests passing in the normal build. One commit per step or per batch
of classes, so a reviewer can follow along.

**T0. Fix what blocks measuring** (small, under one session).
* *Done 2026-11-08.* The `VicarTiledFile::read_tile` index (§3.9 item 1). Every tile spans whole lines, so every read
  ends at the last sample and the existing `vicar_tiled_file/basic_test` already hits the case; added
  `vicar_tiled_file/multiple_tiles` (3-line tiles, read backwards, so it also covers the multi-line loop and the
  reopen after the last line). Checked in the `-O0` coverage build: the 15 VICAR test cases that aborted there pass.
* *Done 2026-11-08.* `script/vicarb.in` (§3.9 item 2): sources `etc/afids/setup_afids_env.csh` when it exists (conda
  afids), and falls back to the top-level `setup_afids_env.csh` otherwise, so older non-conda installs such as
  `/opt/afids` keep working. Checked in the coverage build (prefix outside the env): the old script fails with
  `V2TOP: Undefined variable`, the new one runs. The `vicarb` tests ran on rifle in the normal build (they are among
  the passing Python tests, §3.11).
* pytest's temporary directory (moved here from main plan Phase 0 step 4): `python/tests/pytest.ini` uses
  `--basetemp=./pytest_tmp`, so two runs from the same directory (a coverage run and a normal run, or two parallel
  sessions) empty each other's directory. Pass `--basetemp=$(abs_builddir)/pytest_tmp` from `python.am`, as the
  skeleton does, and give coverage runs their own.

**T1. Coverage tooling, made repeatable** (about one session). *Done 2026-11-08; rifle baseline in §3.11
(2026-11-10):* gcovr 8
is in the env; `script/coverage.sh [--no-build|--cpp-only|--python-only] <build dir>` (or `make coverage`, which uses
`../build-coverage` next to the build directory; `COVERAGE_BUILD=` and `COVERAGE_FLAGS=` override) builds, runs and
writes `<build dir>/coverage/summary.md`, `html/index.html` and `uncovered/` (per file, the line ranges not run);
`script/coverage_summary.py` makes the summary from the JSON. The `AX_CODE_COVERAGE` lcov rules and their m4 macros
are removed. The frenchpeas baseline it gives matches §3 (57.4% C++ alone, 62.4% with Python; 61.5% of the Python
package; 523 of 3,573 wrapped methods; 90 of 392 constructible classes).
* Add `gcovr` to `env/linux/pixi.toml`, re-solve and `make update-lock` (pytest-cov is already in the env). The osx
  files get it the next time someone updates the env on a Mac (`update-lock` writes the lock for the OS it runs on).
* `script/coverage.sh <build dir>`: Appendix A's recipe, writing an HTML report plus the summaries used in §3 (area
  table, distinct-line totals, largest gaps, `serialize` classes run, wrapped methods called from Python). Replace
  the lcov rules in `common.am` (§3.9 item 3) with a `make coverage` target that calls it, or remove them.
* *Done 2026-11-10.* Record the baseline on rifle (with MSP, ISIS and `/raid`), and add it to §3 (§3.11).

**T2. Triage untested code** (maintainer decisions, one sitting, before writing tests for these files).
For each file at 0% or under 30%, each unconditionally skipped test, and each never-run program: **test it, delete
it, or accept it as untested** (with the reason, listed in §8). `develop_2_0` allows removing API, and deleting dead
code is cheaper than testing it. Candidates are the 0% lists in §3.3 and §3.7 and the CartLab and Mspi code
(CLAUDE.md calls CartLab "mostly for backwards testing"). Downstream projects (ECOSTRESS, OCO-3, MSPI and others)
decide what is live, which the geocal tree can't show. Also: the list of programs used in production (target 7).

**T3. Generic tests** (about 3–5 sessions): table-driven tests that cover a lot per line of test code.
* **(a) C++ serialization round trip for every class**: one test instance per serializable class (the list in
  §3.4 plus the 174 already run), written and read back through `serialize_write_string`/`serialize_read_string`,
  then compared (`operator<<` text, and a few accessors). Design the instance table so main plan Phase 0 step 5 uses
  it to write the golden archives.
* **(b) Printing**: `operator<<` for every class in the same table (it's what Python `str()` shows).
* **(c) Derivatives**: every `...WithDerivative` / `AutoDerivative` / `ArrayAd` function checked against finite
  differences with one shared helper. This covers much of `auto_derivative.h`, `array_ad.h` and the `*_with_derivative`
  code, which Phases 4 and 7 change.
* **(d) Python bindings**: for every wrapped class, construct it (or get it from a factory), call `str()`, pickle
  round trip, read every property. The table is the Phase 6 acceptance test, so it tests behavior only (§6).
* **(e) Programs**: each program in `python/bin` runs with `--help` and exits cleanly. That catches import errors,
  the likeliest breakage from the renames in Phases 5–6.

**T4. Targeted C++ tests** (about 8–12 sessions), in order of what the later phases change:
1. `swig_rules/lib` and `Support`: the serialization functions, `auto_derivative.h`, `array_ad.h`, `tiled_file`,
   `generic_object_map` (Phases 4, 5, 7).
2. Interface base classes, which every downstream project uses and Phase 5 changes the signatures of:
   `raster_image.cc`, `image_ground_connection.{h,cc}`, `tie_point.cc`, `rpc_image.cc`,
   `raster_image_multi_band.cc`, `with_parameter.cc`, `ipi.cc`, `igc_collection.cc`.
3. Code whose library is replaced: GSL users for Phase 3 (`glas_gfm_camera`, `rsm*`, `geocal_rpc`, the
   `geocal_gsl_*` wrappers), FFTW (`phase_correlation_matcher`, `geocal_fftw.h`), libsdbx for Phase 2
   (`location_to_file`), and the Boost pieces Phases 1–2 remove.
4. Production code: orbits and corrections (`orbit_offset_correction`, `orbit_des`, `orbit_piecewise_correction`,
   `orbit_time_shift`, `spice_helper`, `spice_kepler_orbit`), `igc_rolling_shutter`, `igc_map_projected`,
   `quaternion_camera.h`, the RSM family (`rsm`, `rsm_grid`, `rsm_multi_section`, the covariance and adjustable
   parameter classes), `gdal_raster_image`, `geocal_gdal`, `ogr_coordinate`, the image matchers and resamplers.
5. CartLab and Mspi, as decided in T2.

At least one failure-path test per class where there is a natural one (main plan §0.3 item 3).

**T5. Targeted Python tests** (about 2–4 sessions): the modules in §3.5, largest gaps first (`tie_point_collect`,
`tie_point_extension`, `glas_gfm`, `image_ground_connection`, `dem_generate`, `local_target`, `shape_file`,
`job_database`/`job_handle`, `warp_image`, the reflectance classes). The ISIS, MSP and Mars modules are measured on
rifle.

**T6. Program tests** (about 1–2 sessions). *Done on frenchpeas 2026-11-09* (§4.1 target 7): one real run on small data for each production program from T2.

**T7. Re-measure and record** (under one session). *Done on frenchpeas 2026-11-09* (§3.10, §4.1, §8) *and on
rifle 2026-11-10* (§3.11, §4.2). Rerun `script/coverage.sh` on rifle and frenchpeas, check §4, put
the numbers in §3, list the accepted exceptions in §8, and record the test counts and runtimes as the baseline for
main plan Phase 0. Tags: `phaseT-tests`, `phaseT-tests-rc2`, `phaseT-tests-rc3` (final; see Status).

## 6. How to write the tests

* **Test behavior through the public interface**, not implementation details, so the tests survive the later
  phases unchanged.
* **Prefer expected values that don't come from the code under test**: hand calculations, published or reference
  values, round trips (image → ground → image, write → read, forward → inverse), consistency checks (derivatives
  against finite differences, two classes that should agree, such as `IgcRayCaster` against the IGC it wraps).
  Recorded output ("characterization" values) only where nothing independent exists, marked as such in a comment.
* **Tolerances that survive library changes**: Phase 3 swaps GSL's solvers for Eigen's, and the compiler and
  optimization level change between builds, so results move in the last few digits. Compare at a tolerance the
  physics needs (for example 1e-8 relative, or a fraction of a pixel), not 1e-14.
* **Data**: generate synthetic data in fixtures (`KeplerOrbit`, `IgcSimulated`, `MemoryRasterImage`, the Python
  fixtures in `tests/fixtures/`). New files in `unit_test_data` should be small (under about 1 MB each; ask before
  adding more). Tests that need JPL-only data stay conditional and are counted in the rifle numbers.
* **C++ tests are C++17 with `boost::shared_ptr`** (`develop_2_0` is C++17 until main plan Phase 0 step 3a); Phase
  5's conversion script converts them with the rest of the code.
* **Python tests must not depend on SWIG details** (`.this`, proxy type names, `SwigPyObject`), so they run unchanged
  under nanobind. Tests that are about SWIG specifically get a marker or comment saying so.
* **A test that finds a bug**: Python, `pytest.mark.xfail(strict=True)` with the reason; C++, a separate test case
  marked with `boost::unit_test::expected_failures` (or disabled with a comment). Fix it in Phase T if it is small
  and local, as in T0; otherwise list it in §8 for main plan Phase 0 step 9 (the bug-fix step, whose fixes are also
  considered for `maintain_1.28`). Phase T doesn't change library behavior otherwise.
* **Check that a new test can fail** (main plan §0.3 item 4): break the code once, or at least confirm in the
  coverage report that the test runs the lines it's meant to.

## 7. Effort

To reach the targets from the frenchpeas numbers: about 7,600 more C++ lines run by the C++ tests (80% of 33,481 is
26,800; 19,158 now), about 1,600 more Python statements (fewer on rifle, where the ISIS and MSP modules run), plus
the generic Python and program smoke tests. At 30–50 newly covered lines per test case, that's 200–300 C++ test
cases and 100–150 Python tests.

| Step | Sessions (rough) |
|---|---|
| T0 fixes | < 1 |
| T1 tooling and rifle baseline | 1 |
| T2 triage | one maintainer sitting |
| T3 generic tests | 3–5 |
| T4 targeted C++ | 8–12 |
| T5 targeted Python | 2–4 |
| T6 programs | 1–2 |
| T7 re-measure | < 1 |
| **Total** | **about 16–26** |

A "session" is a working session writing and checking tests (incremental build of the test program, run, check
against an independent value). The C++ test build takes about 2 minutes after a change. T3 and T4 split by area, so
sessions can run in parallel in separate worktrees and build directories (after T0's pytest directory fix). Deleting
dead code in T2 reduces T4.

## 8. Accepted exceptions and bugs found

The T2 proposals are in `test_expansion_triage.md`; the maintainer decided most of them on 2026-11-09 (its §5), which
the table below follows.

| File or test | Decision | Reason |
|---|---|---|
| `lib/Mspi/air_mspi_*` | live; accepted untested on frenchpeas; measured on rifle: 80.9% C++ alone, `air_mspi_igc_collection.h` 35% accepted | needs MSPI-Shared |
| `lib/Msp/msp.{h,cc}` | accepted for the C++ tests alone | used only from Python (51–62% with it) |
| AirMSPI V005 HDF5 file on rifle | open item | GDAL can't parse its HDF-EOS `StructMetadata`, so no `MapInfo` (§3.11) |
| `lib/CartLab/landsat7_*` | live; tested with a synthetic tile set (272 KB) | |
| `lib/CartLab/trex_dem.{h,cc}`, `srtm_dem`, `copernicus_dem`, `mola_dem_file`, `spice_dem`, `did_datum` | SRTM: tested with a synthetic tile set (284 KB); the rest accepted. On rifle TREX and Copernicus run through the Python smoke table with the rifle data; `trex_dem.{h,cc}` are 14%/34% C++ alone, 61%/78% with Python; `mola_dem_file`, `spice_dem` (Dawn data) and `did_datum` (`/data/bank` file) still need data not on rifle | need `/raid` or Mars data |
| `sdp_helper.h` | proposed: accept | needs the EOS SDP toolkit |
| `swig_rules/lib/python_lib_init.h` and the other Python-only headers | proposed: accept (C++ tests alone) | run only from Python (82.8% with it); replaced by nanobind in Phase 6 |
| `lib/Msp/igc_msp.{h,cc}`, `igc_msp_test.cc` | removed | not built; replaced by `igc_msp.py` |
| `paint_class` | removed (f6c06e16) | no users |
| `worldview2_cloudmask`, `image_point_display` | kept; tested | maintainer decision |
| `python/bin/tiepoint_to_error` | production: ported to Python 3, tested | |
| `python/bin/abachd` | no real-run test | needs WorldView NITF with IMD, SRTM and AFIDS `accck` |
| `findepend.py`, `gen_geneplot_cmd.py` | removed (f6c06e16) | developer scripts |
| The 12 remaining unconditional Python skips | accepted (maintainer, 2026-11-09) | one-time development scripts and tests needing data at fixed paths; kept for reference |
| Target 4: 8 serializable data classes not round-tripped in C++ (`TrexDem`, `TrexDemData`, `TrexLwmData`, `GdalTrexDem`, `GdalTrexDemData`, `CopernicusLwmData`, `DidDatum`, `SpiceDem`) | accepted (maintainer, 2026-11-10) | the C++ instance table doesn't find their data; TREX and Copernicus run in the Python smoke table on rifle; `DidDatum` and `SpiceDem` need data not on rifle |
| Target 6: 15 of 393 wrapped classes not constructed from Python | accepted (maintainer, 2026-11-10) | protected constructors, data not available, or bugs listed below (`QuickBirdOrbit`, `SpotOrbit`); listed in `python/tests/swig_smoke_table.py` |
| Target 6: 10 of 210 SWIG modules with none of their own methods called | accepted (maintainer, 2026-11-10) | functors and GSL wrappers that can't be called from Python, and modules needing data not on rifle (down from 16 on frenchpeas, where the AirMSPI and DEM modules had no data) |

All library bugs Phase T fixed are listed in `RELEASE_NOTES_2.0.md` ("Bug fixes found by the Phase T test
expansion"); each has a test that failed before the fix. Details by round are in `test_expansion_notes.md`.

Bugs found (besides §3.9):

| Bug | Test | Fixed in |
|---|---|---|
| `VicarTiledFile::read_tile` index one past the end | `vicar_tiled_file/basic_test`, `multiple_tiles` (abort in `-O0` builds) | T0, 2026-11-08 |
| `script/vicarb.in` for non-env installs | manual run from the coverage build | T0, 2026-11-08 |
| `VicarArgument::arg`, `IbisColumn` index element 0 of an empty vector (§3.9 item 3) | `ibis/zero_rows`, `picmtch5_test.py` at `-O0` | T1, 2026-11-08 |
| About 35 more (some entries cover several), found by the T3–T5 tests | see `RELEASE_NOTES_2.0.md` | T3–T5, 2026-11-08/09 |
| `MeasuredTimeTable::time{,_with_derivative}` read one past the end of the time list at `max_line() + 1` (§3.11 item 1) | `time_table/measured_time_table_range_ends`, `mars_igc_test::test_igc_mex_hrsc` at `-O0` | found on rifle, 2026-11-10 |

Also found on rifle (2026-11-10), all fixed: the smoke-table DEM entries used one directory and variable for every
class, 30 failures (§3.11 item 2); `serialize_all_instances` didn't compile with MSPI-Shared (item 3); stale modules
left in the installed `geocal_swig` (item 4); `make coverage` broke four ways (item 5).

**Bugs found and not fixed (for main plan Phase 0 step 9).** Each is an expected failure in a C++ test
(`expected_failures(N)`), an `xfail(strict=True)` in a Python test, or (for crashes, which a test can't survive)
avoided in the test and written down here. A strict xfail or expected failure fails once the bug is fixed, as a
reminder to turn it into a normal test. Details and line numbers: `test_expansion_notes.md`.

* Orbits and time: `PosCsephb::pos_vel(TimeWithDerivative)` reads one past the end at the last point;
  `AttCsattb::att_q(TimeWithDerivative)` interpolates the unflipped quaternion (`orbit_des/att_csattb_sign_change_derivative`);
  `OrbitQuaternionList::position_cf` uses `q1` velocity at both ends (273 m); `YprOrbitData(QuaternionOrbitData,
  order)` always decomposes ZYX (`round_trip_other_orders`); the unix toolkit leap second table uses 365-day years
  (`geocal_time/unix_leapsecond_table`); `IgcCollectionRollingShutter` round trip off by 0.08 sample.
* Image ground connections and cameras: `Ipi::time_with_derivative` ignores position derivatives and skips the
  `max_frame_extend` filter; `IpiImageGroundConnection::image_coordinate_jac_parm` sample derivative ~10% off
  (`jacobian_sample_time_coupling`); `OrbitDataImageGroundConnection` with `NoVelocityAberration` round trip off 1.5
  samples; `sc_look_vector(Gc, Ref)` derivative and plain versions differ in length; `GroundMspiIgc::image_coordinate`
  inverts only to ~2 samples; `ray_cast_ground_coordinate` uses 1e6 as DEM accuracy (km errors).
* RSM: `RsmGrid::max_x/y/z` and `fit` off by one node (`rsm_grid/max_is_last_node`, `set_z_range_fit`);
  `RsmMultiSection::fit_start(Data)` leaves the range unset and GSL aborts; `RsmGrid` TRE sample scaling uses the row
  digit count; `activate_ground_correction` skips parameter 27; `RsmBParameterDesc` G-type TRE is a TODO;
  `Rsm.polish_intersection` bracket error at the exact solution.
* Raster and matching: `ImageMaskImage::area_any_masked` edge case; `PyramidImageMatcher` with
  `only_accept_finest_resolution` (`only_finest_with_coarse_start`) and never matching at full resolution;
  `RasterAveraged`/`RasterSubSample` RPC offsets not scaled (`rpc_averaged_coordinate`); `MagnifyBilinear` and its IGC
  disagree by 0.25 pixel; `array_local_median` repeat corners; `DoughnutAverage` gore check
  (`no_gore_is_window_based`); `QuadraticGeometricModel` stops refitting after serialization (`serialize_observer`)
  and aborts with no tie points; `TiledFile::read_ptr` misses unflushed tiles (`block_read_after_unflushed_write`);
  `gdal_rpc` writes offsets with `%.4f` (`rpc_small_scale_precision`); `Fftw2dForward.data_out` row stride;
  `ImageMatcher.match` returns an uninitialized location on failure.
* VICAR: `VicarFile::set_rsm` and `set_igc_glas_gfm` both write `<stem>.xml`; no double label type on read back;
  byte-swapped REAL/DOUB in `VicarLiteFile`; compressed VICAR write fails (RTL -82); AFIDS `gtproj2` needs
  `IbisColumn.data`, which the 2.0 wrapper lacks (`warp_image` real runs).
* Serialization: `WorldView2CloudMask`, `MemoryDem`, `ImageMaskImage`, `QuickBirdTimeTable`, `MemoryMultiBand` not
  registered; `VicarCartLabMultifileSetup` can't be read back; `AirMspiIgc` pickle fails on `title`.
* Crashes from Python (SWIG and null pointers): `RasterImage.is_geodetic_360` with no `MapInfo`; `data` on non-memory
  rasters; `MemoryDem.elevation_data` heap corruption; empty `parameter_mask_` in `ArgusCamera`, `QuickBirdCamera`,
  `MspiCamera`; printing default-constructed RSM parameter and covariance classes, or `IgcRollingShutter` with no
  image; `BoostArrayAutoDerivativeDouble_3[i]` out of range; `Quaternion_double.from_matrix` aborts; `LsmMatcher`
  bad arguments `bad_alloc`; `hdf_file` reading a non-string attribute as strings.
* SWIG API gaps: Python 2 `__div__` only (`AutoDerivativeDouble`, quaternions), no unary minus, no rich comparison on
  `TimeWithDerivative`; `Exception("hi").what()` dangling pointer; `QuickBirdOrbit`, `SpotOrbit` unconstructible;
  `Vector_X` of shared pointers can't be built or appended from Python; `GdalBase` properties missing `_v_` methods;
  `RsmPolynomial.set_rpc_coeff`; `Geodetic360.longitude`; `number_file_read`/`number_tile` missing on some rasters;
  `BlitzArray_*_5..8` constructors; about a dozen opaque return types (list in the notes).
* Python: `air_mspi_igc.py` `view_azimuth` bilinear weights swapped; `shape_file.py` dead `.shp` check.
* Found in the T2 follow-up: `warp_image` grid warp (`nah`/`nav`) output doesn't match the input
  (`warp_image_test::test_warp_image`); `ImagePointDisplay::initialize` never called (`image_point_display/color_table`);
  `SrtmDem` deserialization reads `ELEV_ROOT`.

## 9. Relation to the rest of the plan

* **Main plan Phase 0 step 2** (baseline env): done on frenchpeas on 2026-11-08. The build env matches the committed
  lock (`make update-env`), including the afids `libblitz-1.0.2-hb0f4dca_1000`, and the clang tools are back in it.
* **Phase 0 step 4**: its coverage item and its pytest temporary directory item move here (T1, T0). The sanitizer
  and `_GLIBCXX_ASSERTIONS` builds stay in Phase 0; T0's fix means they won't trip over `VicarTiledFile`.
* **Phase 0 step 5** (golden archives): uses T3(a)'s table of one instance per class.
* **Phase 0 step 9** (bug fixes): gets the bugs Phase T finds and doesn't fix.
* **Every later phase**: add the coverage numbers to the baseline each phase records (main plan §5, "How each phase
  runs"), and don't let a phase lower the C++-tests-alone number.
* **The skeleton's third fix plan** (T0–T2 there) is independent of Phase T. It only has to come before Phase 0
  step 9, which ports its fixes.

## 10. How the work was organized

T3–T5 were written by Sonnet subagents in parallel, each in its own git worktree (`/data2/smythdata/geocal-wt/<name>`,
branch `phaseT-<name>` from `develop_2_0`) with its own C++ build directory (`geocal-build/wt-<name>`, configured with
`-Wl,--enable-new-dtags`, tests run with `LD_LIBRARY_PATH=<build>/.libs`). Python-only agents used the env's
installed `geocal_swig` with `PYTHONPATH` on the worktree's `python/`. Agents committed to their branch, one commit
per class or batch, with library fixes in separate commits each with a test that failed first, and unfixed bugs as
expected failures. The coordinator reviewed each branch's library changes, merged it into `develop_2_0`, ran both
suites, and recorded the agent's report in `test_expansion_notes.md`; between rounds `make coverage` gave fresh
`uncovered/` lists to target. Rounds: C++ interface (3 rounds), implementation (2), serialization table and
CartLab/Mspi (2), RSM and the GSL/GDAL/FFTW/libsdbx users (2), Python bindings (2), Python modules (2). Gotchas:
worktree runs need `dummy.pdf` and `test_out/` in the run directory; `rsm_nitf` doesn't run in worktree builds (no
installed `boost_nitf_rsm`); `Makefile.in` changes from maintainer mode were reset before merging and regenerated on
`develop_2_0`.

The rifle work (T1 baseline, T7, the fixes in §3.11) was done in the main checkout on rifle, not in worktrees, with
the coverage build at `/ldata/smyth/geocal-build/build-coverage`.

## Appendix A: coverage recipe (as run on 2026-11-08)

```bash
# In a separate build directory, using the build-pixi env.
mkdir -p ../geocal-build/build-coverage && cd ../geocal-build/build-coverage
pixi run --manifest-path ../build-pixi bash
../../geocal-repo/configure --prefix=$PWD/inst --without-documentation \
  CPPFLAGS="$(echo $CPPFLAGS | sed s/-O2//g)" \
  CXXFLAGS="$CXXFLAGS -O0 -g --coverage" CFLAGS="$CFLAGS -O0 -g --coverage" \
  LDFLAGS="$LDFLAGS --coverage -Wl,--enable-new-dtags"
make -j 12 all && make install PYTHON_EDITABLE_MODE= && make -j 12 geocal_test_all
# Before T0 fixed script/vicarb.in (2026-11-08), the installed vicarb had to be moved aside:
# mv inst/bin/vicarb inst/bin/vicarb.broken

# C++ tests. LD_LIBRARY_PATH (with the RUNPATH from --enable-new-dtags) makes the
# test load this build's libgeocal, not the env's installed one.
find . -name '*.gcda' -delete
LD_LIBRARY_PATH=$PWD/.libs ./geocal_test_all
gcovr -j 12 -r ../../geocal-repo . --gcov-executable $CONDA_PREFIX/bin/x86_64-conda-linux-gnu-gcov \
  --gcov-ignore-parse-errors=all --filter '.*/geocal-repo/(lib|swig_rules/lib)/' \
  --exclude '.*_test\.cc' --exclude '.*/unit_test_support\..*' --exclude '.*/global_fixture.*' \
  --exclude '.*/test_all\.cc' --exclude '.*/lib/GeoCalCore/Support/boost/.*' --json cpp_only.json

# Python tests. Don't set LD_LIBRARY_PATH (it breaks vicarb); the installed
# _swig_wrap.so already has inst/lib first in its RUNPATH.
find . -name '*.gcda' -delete
export PATH=$PWD/inst/bin:$PATH
export PYTHONPATH=/path/to/geocal-repo/python:$PWD/inst/lib/python3.13/site-packages:$PYTHONPATH
cat > coveragerc <<EOF
[run]
source = geocal
omit = */geocal/docopt.py
patch = subprocess
EOF
(cd /path/to/geocal-repo/python && pytest -n 10 --cov --cov-config=$OLDPWD/coveragerc \
   --cov-report=json:$OLDPWD/py.json tests)
gcovr ... (same options) --json py_cpp.json
gcovr --add-tracefile cpp_only.json --add-tracefile py_cpp.json --json combined.json --print-summary
```

Notes:
* On rifle, `make coverage` is run from `build-pixi` inside `pixi run`. The four fixes in §3.11 item 5 (stripped
  `CXX`, `pwd -P` source path, no `LD_LIBRARY_PATH` for the Python run, MSP and MSPI-Shared configure flags) mean it
  works there without manual steps.
* gcovr isn't in the env yet (T1 adds it); `pixi exec gcovr` runs it from a temporary env. Pass the conda `gcov`, not
  the system one, so it matches gcc 15.
* Count distinct lines from the JSON (a line is covered if any of its instantiations ran) for the §3 numbers.
* For the binding numbers (§3.6), run gcovr with `--filter '.*/bindings/.*_wrap\.cc'` after the Python run and
  count the `_wrap_*` functions, leaving out `SwigPyIterator`, `new_`/`delete_`/`disown_`, `swigregister`/`swiginit`
  and the `__str__`/pickling functions.
* A pytest worker that crashes loses its coverage data, so check the run for "node down" before trusting the Python
  numbers.
