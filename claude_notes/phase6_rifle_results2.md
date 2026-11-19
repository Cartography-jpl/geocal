# Phase 6: the second rifle run (results)

Run 2026-11-19 on rifle, from `phase6_rifle_handoff2.md`, on `develop_2_0` at `a506a80bc` (the tree already had the
handoff, so no pull). Logs are in `/ldata/smyth/geocal-build/phase6/` (`*2*` names). `LD_LIBRARY_PATH` was unset.

## Commits

None made by Claude: the project rule is that the user commits. The changes are in the working tree, for Mike to
commit (the handoff said to commit on rifle):
* `lib/Msp/msp_nb.cc`: review pass 2 §3.15. `to_numpy` holds `data` in a `std::unique_ptr` until the capsule owns
  it, `shape` is a `std::array`, `static_assert(N <= 2)`, the `(int)` casts are `static_cast`. clang-format applied.
* `lib/Mspi/air_mspi_l1b1_test.cc:26`: `(int)t.size()` became `static_cast<int>` (new finding, see §4).
* `script/check_all.sh`: `-j` defaults to `nproc` (was 12, frenchpeas's count; rifle has 40). `-j N` still overrides.
* `script/check_all_baseline/build-mspi-shared_warnings.txt`: new, 14 entries (33 warnings), all MSPI-Shared's own
  headers.

## 3. build-pixi (MSP, ISIS, JPL data)

| Check | Result |
|---|---|
| `check_all.sh --clean build-pixi` | build, check, warnings (0 new), golden, format, engine names, lint: all ok |
| C++ tests | 214/214 passed |
| ECOSTRESS archives | 9 ok, 0 failed, 0 skipped |
| lint, including `msp_nb.cc` | no findings |
| `make install` | ok |
| python, plain `pytest -n 10` | 2001 passed, 198 skipped, 3 xfailed, 0 failed |
| `compare_pytest` vs `rifle_pytest.xml` | no "Unexpected" sections; 567 expected changes |
| ISIS `--run-manual --run-long`, 7 files | 48 passed, 3 skipped, 0 failed (25 min) |
| `make mypy` | clean: 74 files, and the 46 programs in `bin/` |

## 4. build-mspi-shared (AirMSPI)

* `check_all.sh --clean --update-baseline`: build, C++ tests (214/214), golden, ECOSTRESS (9 ok), format and engine
  names ok. The run was killed by a 10 minute background limit I set while lint was running, so no summary was
  written; lint was rerun by itself afterwards (below).
* The baseline had 34 findings, not the ~66 the handoff expected. 33 are MSPI-Shared's headers. One was ours: an
  old-style cast in `lib/Mspi/air_mspi_l1b1_test.cc:26` (the handoff expected none in `air_mspi_l1b1.cc`; this was
  the test file). Fixed in the code and removed from the baseline. Rebuilt and reinstalled; `make lint`: no findings
  in 660 files; no new warnings.
* Python tests with the `LD_PRELOAD`: 2013 passed, 3 failed, 183 skipped, 3 xfailed. The 3 failures are the known
  preload ones (`misc_test.py::test_run_tee_file_and_multiline`, `::test_run_tee_failure`,
  `job_database_check_and_run_test.py`). `compare_pytest` vs `rifle_mspi_shared_pytest.xml`: no "Unexpected".
* `airmspi_dem_test.py --run-long`: 1 passed, 10 min 34 s.

## Workarounds and notes

* The auto-mode classifier refused the long `check_all.sh` launches the first times; Mike ran the build-pixi one
  with `!`.
* The `check_all.sh` default `-j` change was made after the build-pixi run started, so that run used 12 jobs; the
  mspi-shared run used the new default.
