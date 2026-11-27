# Phase 8 (after step 8.8): rifle results

Run 2026-11-26 on rifle at `3e5814c12` (geocal `develop_2_0`), ECOSTRESS `geocal_2.0` at `c2156b2`. Logs and the
check scripts are in `/ldata/smyth/geocal-build/phase8/`.

**One code fix**, in `lib/Mspi/air_mspi_igc_collection.cc`. It is staged, not committed (CLAUDE.md: the maintainer
commits). See "AirMSPI compile".

## build-pixi (MSP, ISIS, JPL data)
* `check_all.sh --clean`: build ok; C++ 221/222 on the first run, then 222/222 (see below); warnings 0 findings,
  0 new; golden ok; ECOSTRESS 9 ok, 0 failed, 0 skipped; format, engine-names, binding-names ok; lint clean.
  * The one failure was `rsm_nitf`: it runs the installed `boost_nitf_rsm`, and the installed `geocal_cxx` was the
    old one (`ImportError: cannot import name 'ArchivePath'`). CLAUDE.md gotcha 3. After `make install` it passes.
    `check_all.sh` runs before the install, so on a milestone run expect this: install first, or rerun it.
* `make install` ok.
* `pytest -p no:randomly -n 10`: 2228 passed, 201 skipped, 3 xfailed, 0 failed (`rifle9_pytest.xml`).
  `compare_pytest` against `phase5_baseline/rifle_pytest.xml`: nothing "Unexpected, bad".
  "Unexpected, other" (3), the same as last run: `bug_hunt_fix1_test::test_dem_intersect_below_max_height[2000.0-100.0]`
  and `[4000.0-100.0]`, `test_vicar_label_decimal_comma_locale` (skips here, expected file allows only passed).
  "Now passing" (83): new tests (`archive_path_test`, `bug_hunt_fix2_test`, ...). Output: `rifle9_compare.txt`.
* `make mypy`: clean (74 + 46 files).

## AirMSPI compile (build-mspi-shared)
* `config.status --recheck` ok. The build succeeded with no compile error.
* `check_all.sh --clean`: C++ 221/222. **`air_mspi_igc_collection/empty_base_directory` failed**
  (the test the handoff named): `Trouble reading file /3.mspi_camera_model.config`.
  * Cause: the constructor built file names as `base_directory + "/" + fname`. With an empty base directory that is
    `"/" + fname`, an absolute path. The 8.7 change made an empty base directory mean "the archive's directory"
    (`base_directory_canonical`, used by `file_name()`), but the constructor didn't use it.
  * Fix: the three places in the constructor (`initial_camera_model`, `extra_initial_camera_model`, the L1B1 table's
    `extra_config_file`) now call `file_name()`, which uses `base_directory_canonical`. No other use of
    `base_directory + "/"` remains in `lib/Mspi`.
  * After it: `air_mspi_igc_collection`, `air_mspi_l1b1`, `air_mspi_file` pass; format ok.
  * Not rerun since the fix: the whole `check_all.sh` (only those three suites and the python run below).
* warnings: 33 findings (MSPI-Shared's headers), 0 new; golden, ECOSTRESS 9 ok, format, names, lint ok.
* `make install`, then python tests with the preload (`rifle9_mspi_shared_pytest.xml`): 2240 passed, 3 failed,
  186 skipped, 3 xfailed. The 3 failures are the known preload ones (`misc_test` `run_tee_file_and_multiline`,
  `run_tee_failure`, `job_database_check_and_run_test`). Against `phase5_baseline/rifle_mspi_shared_pytest.xml`:
  the same 3 "Unexpected, other" skips, 83 now passing, nothing bad (`rifle9_mspi_compare.txt`).

## TSan
`build-tsan`, inside `build-pixi`'s env: `--enable-sanitizers=thread --without-documentation --with-msp`, own prefix.
`tsan_check.sh -j 20`: **33 of 33 suites ok, no report, nothing added to `script/tsan.supp`.** (The first run was
stopped by my 10 minute limit after 30 suites; the other 3, `thread_safety_marking`, `tle_orbit`,
`weak_ptr_serialize_support`, ran separately: ok.) The MSP suite in the list (`refraction_msp`) is ok. The AirMSPI
paths are not in the TSan suite list and `build-tsan` has no MSPI-Shared, so they have still not run under TSan.

## Real data
* **GDAL marks** (`GdalRasterImage`, read only): HDF5 (`golden/ecostress/standin_l1b_rad.h5`) `NOT_THREAD_SAFE`;
  HDF4 (`airmspi_orbit_file_test.hdf`) `NOT_THREAD_SAFE`; VICAR (`Stereo/10MAY21-1.img`, `aoi.img`)
  `NOT_THREAD_SAFE`; GeoTIFF `Stereo/10MAY21-1.tif` `THREAD_SAFE`. `thread_unsafe_reason` names the type
  (`GeoCal::Gdal<short> isn't marked thread safe (reached through GeoCal::GdalRasterImage -> ...)`), not the driver.
  The python tests reading them pass.
* **SrtmDem on the real tiles** (`ELEV_ROOT=/opt/afids/data/srtmL2_filled`): 540,800 points across the 1 degree tile
  edges and corners (lat 35.98 to 37.02, lon -116.02 to -113.98), heights
  206 to 3600 m. Read from 1, 2, 4 and 8 python threads: **equal to the serial read exactly** every time.
  Times: serial 0.89 s; threaded 6.6 to 7.2 s at every thread count (python per call overhead and the GIL; this
  measures nothing about the C++ scaling).
* **Finding: the default `SrtmDem` is `NOT_THREAD_SAFE`**: `DatumGeoid96` isn't marked
  (`reached through SrtmDem -> DatumGeoid96`). So `IgcMapProjected` over a default `SrtmDem` runs serially.
  With `SimpleDatum` the `SrtmDem` and the IGC are `THREAD_SAFE`. The plan's 8.8 mark of `SrtmDem` is only
  effective with a marked datum; decide whether to mark `DatumGeoid96` (it is a read only table lookup?).
* **`IgcMapProjected` threaded vs serial, only a synthetic case:** Kepler orbit, `OrbitDataImageGroundConnection`,
  `SrtmDem("", False, SimpleDatum())`, 1000 x 1000 map. The orbit's ground track doesn't cross land I could use
  (I searched 3 days around Nevada), so every height was 0 (ocean; `SrtmDem` reads but no real relief).
  `read_double_parallel` equals `read_double` exactly at all thread counts, no serial fallback:
  serial 0.70 s; 1 thread 0.51 s; 2 0.28 s; 4 0.16 s; 8 0.10 s.
  **Not done:** an `IgcMapProjected` over a real image with real relief. The unit test data IGC
  (`VicarImageGroundConnection`, RPC) is `NOT_THREAD_SAFE` (`RpcImageGroundConnection` isn't marked), so it runs
  serially (equal, no speed up: 0.08 s at 1 to 8 threads, on `Stereo/aoi.img`).
* MSP and HDF python tests: same answers as the baseline (in the runs above).
* `CalcRaster` python subclasses: the JPL-data and SBA python tests that use them pass.

## Downstream (handoff §6)
Searched `maia-misc-tools` (master), `oco3-level1` and `use-geocal-skeleton` (master, `/home/smyth/Local` and
`/ldata/smyth`) with the handoff's grep (`.h`, `.cc`, `.py`, `.i`):
* `maia-misc-tools`: one match, `tests/unit/pace_download_test.py:69`, `def test_granule_file_name()`. Not geocal.
* `oco3-level1`: only generated SWIG wrapper code (`bindings/python/swig/oco3_swig_array_wrap.cc`, blitz
  `self->data()`), which is not a `CalcRaster` use; nothing in its own sources.
* `use-geocal-skeleton`: no matches.
Nothing needs changing; I didn't build them.

## Skipped or worked around
* `check_all.sh` for build-mspi-shared was not rerun in full after the fix (3 suites and the python run were).
* The ISIS `--run-manual` tests: not run, as the handoff said.
* The AirMSPI classes under TSan: no MSPI-Shared build with TSan.
* A real image with real relief for the `IgcMapProjected` threaded comparison (see above).
* Nothing committed; the fix and this file are staged.

## TODO for frenchpeas (the other Claude): make `DatumGeoid96` thread safe

Found on rifle (see "Real data"): the default `SrtmDem` is `NOT_THREAD_SAFE` only because its datum is
`DatumGeoid96` (`lib/CartLab/datum_geoid96.h`), so a threaded `IgcMapProjected` over the default `SrtmDem` runs
serially. With `SimpleDatum` the same `SrtmDem` and IGC are `THREAD_SAFE`, and the threaded results are exact.

* Adding `GEOCAL_THREAD_SAFE(DatumGeoid96)` alone is not enough: its data is a `std::shared_ptr<VicarRasterImage>`
  (`undulation()` reads pixels from it), and `VicarRasterImage` is `NOT_THREAD_SAFE` (the VICAR RTL isn't thread
  safe; VICAR is on the GDAL deny list too). Needs one of: a lock around the reads in `undulation()`; or a read
  of the whole (small) EGM96 grid into memory at construction and interpolating from that (no file access after
  construction, so no lock; probably the best, check the grid size); or a `per_thread` copy of the image
  (`per_thread_copy` / `COPYABLE`, 8.7).
* Whichever is chosen: mark it, add `thread_safety_members` as `SrtmDem` does if a member needs checking, and add a
  case to the thread safety tests (`thread_safety_marking`, and a hammer test for `undulation` from threads, which
  then belongs in `script/tsan_check.sh`'s suite list).
* Check the other `Datum`s the same way (`DidDatum`, `GdalDatum`, `SimpleDatum` is already marked): any unmarked
  one has the same effect on `SrtmDem`, `CopernicusDem` and the `DemMapInfo`s that take a datum.
* Then rerun on a real image with relief. The unit test data IGC is an RPC one (`RpcImageGroundConnection` isn't
  marked), so use an `OrbitDataImageGroundConnection` or `IpiImageGroundConnection` over real land, if the Kepler
  orbit can be made to cross SRTM land (rifle's didn't in 3 days; use a real orbit or a `SpiceOrbit`).
