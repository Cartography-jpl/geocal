# Phase 8 (after step 8.5): rifle results

Run 2026-11-24 on rifle at `0731fe297` (geocal `develop_2_0`), ECOSTRESS `geocal_2.0` at `722edbd`.
**No code changes were needed**: no commits, no fixes. Logs are in `/ldata/smyth/geocal-build/phase8/`.

## build-pixi (MSP, ISIS, JPL data)
* `check_all.sh --clean`: build ok; C++ 216/216; warnings 0 findings, 0 new; golden ok; ECOSTRESS 9 ok, 0 failed,
  0 skipped; format, engine-names, binding-names ok; lint clean.
* `make install` ok.
* `pytest -p no:randomly -n 10`: 2205 passed, 201 skipped, 3 xfailed, 0 failed (`rifle8_pytest.xml`).
  `compare_pytest` against `phase5_baseline/rifle_pytest.xml`: nothing "Unexpected, bad".
  "Unexpected, other" (3, all new tests that skip here, the expected file only allows passed):
  `bug_hunt_fix1_test::test_dem_intersect_below_max_height[2000.0-100.0]` and `[4000.0-100.0]` (observer below the
  surface), `test_vicar_label_decimal_comma_locale` (can't build a de_DE locale). "Now passing" (63): new
  `bug_hunt_fix2_test`, `orbit_derived_test`, `linear_gradient_bad_pixel_detection_test` tests, as expected.
  Full output: `rifle8_compare.txt`.
* `make mypy`: clean (74 + 46 files).

## build-mspi-shared (AirMSPI)
* `config.status --recheck` ok. **The first compile of the AirMSPI code (8.5 group 6) succeeded with no change.**
* `check_all.sh --clean`: build ok; C++ check ok; warnings 33 findings (MSPI-Shared's headers), 0 new; golden,
  ECOSTRESS 9 ok, format, names, lint ok.
* `make install`, then the python tests with the preload: 2217 passed, 3 failed, 186 skipped, 3 xfailed. The 3
  failures are the known preload ones (`misc_test` `run_tee*` x2, `job_database_check_and_run_test`).
  Compared with `phase5_baseline/rifle_mspi_shared_pytest.xml`: same 3 "Unexpected, other" skips as above, nothing bad
  (`rifle8_mspi_compare.txt`).

## SPICE, MSP, IGC collections, OgrWrapper
No meta-kernel failed to load and no new error came from the JPL-data, SBA or MSP tests (all in the python runs
above; the ISIS `--run-manual` tests were not run, as the handoff said).

## Downstream (§6)
Searched `maia-misc-tools` (master), `oco3-level1` and `use-geocal-skeleton` (master) with the handoff's grep
(.h, .cc, .py, .i): **no matches** in any. Nothing needed changing; I didn't build them.

## Skipped
* The optional TSan build (`build-tsan`): not set up.
* `maintain_1.28` backport batch 7: not pulled or tested.
