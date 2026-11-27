# Phase 8 close (step 8.10): rifle results

Run 2026-11-27 on rifle at `179d631ab` (geocal `develop_2_0`), ECOSTRESS `geocal_2.0` at `a844fd0` (code unchanged
since `c2156b2`). Logs and scripts are in `/ldata/smyth/geocal-build/phase8/`. **No code was changed on rifle**, so
there is nothing to merge; this file is the only thing staged.

## Environment
* The user ran `make update-env` by hand (the auto mode classifier blocked it for Claude). `build-pixi` now has
  vicar-gdalplugin 1.14 (`nm -DC gdal_vicar.so | grep rtl_mutex`: one line), expat 2.11.0, auditwheel 6.8.2 and
  patchelf 0.19.3. `make -j 20 all` then `make install` (serial).
* `build-mspi-shared` has no pixi manifest of its own, it builds inside `build-pixi`'s env, so the one update covers it.
* The gcc14 environment and `script/wheel_container_test.sh` were not run.

## build-pixi (MSP, ISIS, JPL data)
* `check_all.sh -j 20 --clean build-pixi`: build ok; C++ 222 of 222 suites; warnings 0 findings, 0 new; golden ok;
  ECOSTRESS 9 ok, 0 failed, 0 skipped; format, engine-names, binding-names, lint ok. It ran after `make install`, so
  `rsm_nitf` passed the first time.
* `pytest -p no:randomly -n 10`: 2236 passed, 201 skipped, 3 xfailed, 0 failed (`rifle10_pytest.xml`).
  `compare_pytest` against `phase5_baseline/rifle_pytest.xml`: nothing "Unexpected, bad".
  "Unexpected, other" (3), the same as last run: `bug_hunt_fix1_test::test_dem_intersect_below_max_height[2000.0-100.0]`
  and `[4000.0-100.0]` (skip: observer below the surface), `test_vicar_label_decimal_comma_locale` (skip: no de_DE
  locale). "Now passing": 91, new tests. Output: `rifle10_compare.txt`. Not compared with `rifle9_pytest.xml`.
* `make mypy`: clean (74 + 46 files).
* TSan (`tsan_check.sh -j 20 build-tsan@build-pixi/pixi.toml`): 42 of 42 suites ok, no report, nothing added to
  `script/tsan.supp` (`tsan3.log`). `build-tsan` is not in maintainer mode, but it built and ran fine.

## build-mspi-shared (AirMSPI)
* `config.status --recheck && config.status`; `check_all.sh -j 20 --clean`: build ok (no compile error); C++ 222 of
  222; warnings 33 findings (MSPI-Shared's headers), 0 new; golden ok; ECOSTRESS 9 ok; format, names, lint ok.
* `make install`, then the python tests with the preload (`rifle10_mspi_shared_pytest.xml`): 2248 passed, 3 failed,
  186 skipped, 3 xfailed. The 3 failures are the known preload ones (`misc_test` `run_tee_file_and_multiline`,
  `run_tee_failure`, `job_database_check_and_run_test`). Against `phase5_baseline/rifle_mspi_shared_pytest.xml`: the same
  3 "Unexpected, other" skips and 91 now passing (`rifle10_mspi_compare.txt`). The AirMSPI tests on real data pass.
  The `AirMspiIgc` osgeo change (HDF-EOS 5 grid fix) gave the same answers.

## Section 2 checks
* **VICAR plugin 1.14 with GDAL's VRT threads.** EMIT's reproduction (`phase8/vrt/run.sh`), default threading, six
  runs: checksum **48310** every time. The geocal path, `Landsat7Global("/arcdata/backup/raid22", 3).create_subset_file`
  (`vrt/l7.py`) over the same window (a hand-built `MapInfo`, since the EMIT shelf needs the `emit` module), four runs:
  identical md5, `gdalinfo -checksum` 48310.
* **Threaded `IgcMapProjected` over the default `SrtmDem`** (`phase8/igc_srtm.py`; `VicarImageGroundConnection` on
  `unit_test_data/Stereo/10MAY21-1.img`, `ELEV_ROOT=/opt/afids/data/srtmL2_filled`, 600 x 600 map, center height
  1280 m). `thread_safety` is `THREAD_SAFE` for both the igc and the map (last run's finding, the default `SrtmDem`
  being `NOT_THREAD_SAFE`, is fixed by `DatumGeoid96`). `read_double_parallel` equals `read_double` exactly at 1, 2, 4
  and 8 threads, and none ran serially. Times: serial 0.19 s; 0.18, 0.10, 0.05, 0.03 s at 1, 2, 4, 8 threads.
* **SBA and tie points on JPL data:** the JPL-data python tests that run `SimultaneousBundleAdjustment` and
  `TiePointCollect` pass in the pytest runs above, with the same results as last run. **Not done:** timing one
  `tie_point_grid` and one SBA step with `number_task=1` and `-1` on a real collection.
* **AirMSPI:** `AirMspiIgcCollection` and `AirMspiL1b1File` unchanged in this range; tests give the same answers.

## Skipped or worked around
* The timing of `tie_point_grid` and the SBA step on a real collection (above).
* `rifle9_pytest.xml` comparison; ISIS manual tests (`--run-manual`) were not part of this handoff.
* The EMIT map info shelf, replaced by a hand-built `MapInfo` over the same window.
