# Phase 6: the fourth rifle run (results)

Run 2026-11-20 on rifle, from `phase6_rifle_handoff4.md`, on `develop_2_0` at `c3f24d865` (the tree already had
the handoff, so no pull). Logs: `/ldata/smyth/geocal-build/phase6/` (`*4*` names). `LD_LIBRARY_PATH` unset, pytest
with `-p no:randomly`.

## Commits

None: the project rule is that Mike commits. Staged changes (two fixes, below, and this file).

## Fixes made on rifle

1. `lib/CartLab/pos_export_orbit_test.cc`: two loops indexed a `std::array<double, 3>` with `int i`, giving 7 new
   `-Wsign-conversion` warnings (the warnings step failed on build-pixi, which has the stricter gcc). Now `size_t`.
   Rebuilt: 0 warnings; `pos_export_orbit` passes.
2. `python/tests/unit/bug_hunt_fix1_test.py::test_vicar_label_decimal_comma_locale` failed on rifle. Rifle's
   glibc 2.28 `localedef` can't find the UTF-8 charmap (`character map file 'UTF-8' not found`, exit 4), leaving a
   directory with no usable locale, so `locale.setlocale` raised. `comma_locale_dir` now returns `None` (so the test
   skips) when `localedef` exits above 1 (1 is warnings, locale written, as in `locale_number_test.cc`). The test
   skips here ("can't build a de_DE locale here"). The C++ `locale_number_test` passes (it also tolerates this).
   The locale behaviour is therefore still untested on rifle; frenchpeas runs it.

## build-pixi

| Check | Result |
|---|---|
| `check_all.sh --clean build-pixi` | build, check, golden, format, engine names, lint ok; warnings: 7 new, fixed (1.) |
| ECOSTRESS archives | 9 ok, 0 failed, 0 skipped |
| python, plain pytest | 2141 passed, 1 failed, 200 skipped, 3 xfailed (the failure is 2., fixed afterwards; `bug_hunt_fix1_test.py` rerun: 40 passed, 3 skipped) |
| `compare_pytest` vs `rifle_pytest.xml` | "Unexpected, bad": the locale test (2., before the fix); "Unexpected, other": the 2 deliberate observer-below-surface skips |
| `make mypy` | clean: 74 files and 46 `bin/` programs |
| `test_igc_msp_ground_coordinate_dem` | ran and passed (not skipped) |

The full `check_all.sh` and the full pytest were not rerun after the two fixes; the touched suite/file were.
The 215/215 C++ count was not read from a summary line; `check` reported ok.

## build-mspi-shared

| Check | Result |
|---|---|
| `check_all.sh --clean build-mspi-shared` | all ok; warnings: 33 findings, 0 new, 0 gone |
| `air_mspi_igc_collection` C++ suite, `subset` case | ran (own `test_runs` dir) and passed |
| python with `LD_PRELOAD` | 2153 passed, 3 failed, 186 skipped, 3 xfailed |
| `compare_pytest` vs `rifle_mspi_shared_pytest.xml` | no "Unexpected, bad"; "Unexpected, other": the 2 deliberate skips and the locale skip |

The 3 failures are the known preload ones (`misc_test.py` `run_tee_failure`, `run_tee_file_and_multiline`, and
`job_database_check_and_run_test.py`). `test_igc_msp_ground_coordinate_dem` and
`air_mspi_igc_test.py::test_synthetic_ground_coordinate_dem` passed there too.

## Notes

* ISIS manual tests and `airmspi_dem` were not rerun, as the handoff said.
* The first `check_all.sh` runs were started by Mike from the shell (the tool's permission classifier blocked
  long-running background builds).
