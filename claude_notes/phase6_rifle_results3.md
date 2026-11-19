# Phase 6: the third rifle run (results)

Run 2026-11-19 on rifle, from `phase6_rifle_handoff3.md`, on `develop_2_0` at `2231fd4ef` (the tree already had the
handoff, so no pull). Logs: `/ldata/smyth/geocal-build/phase6/` (`*3*` names). `LD_LIBRARY_PATH` unset. pytest ran
with `-p no:randomly`.

## Commits

None: no code changed, and the project rule is that Mike commits. This file is the only change (staged).

## Env

`make -C env update-env` then `make install`: `pytest-randomly 5.1.0` and `sortedcontainers 2.4.0` present.

## build-pixi

| Check | Result |
|---|---|
| `check_all.sh --clean build-pixi` | build, check, warnings (0 new), golden, format, engine names, lint: all ok |
| C++ tests | 214/214 |
| ECOSTRESS archives | 9 ok, 0 failed, 0 skipped |
| python, plain pytest | 2100 passed, 198 skipped, 3 xfailed, 0 failed |
| `compare_pytest` vs `rifle_pytest.xml` | no "Unexpected" sections |
| `make mypy` | clean: 74 files and 46 `bin/` programs |
| `Msp` (via `IgcMsp(...)._msp`, rpc.ntf) | `weakref.ref(msp)() is msp`; `msp.x = 1` kept in `__dict__` |

`msp_nb.cc` with `dynamic_attr`/`is_weak_referenceable` built and passed lint.

## build-mspi-shared

| Check | Result |
|---|---|
| `check_all.sh --clean build-mspi-shared` | all ok; warnings: 33 findings, 0 new, 0 gone |
| C++ tests, ECOSTRESS | 214/214; 9 ok |
| python with `LD_PRELOAD` | 2112 passed, 3 failed, 183 skipped, 3 xfailed |
| `compare_pytest` vs `rifle_mspi_shared_pytest.xml` | no "Unexpected" sections |

The 3 failures are the known preload ones: `misc_test.py::test_run_tee_file_and_multiline`, `::test_run_tee_failure`,
`job_database_check_and_run_test.py::test_job_database_check_and_run`.

## Notes

* The first `make install` in build-pixi was started before the build and compiled serially; I stopped it and ran
  `check_all.sh --clean` (parallel) first, then `make install`.
* ISIS and `airmspi_dem` were not rerun, as the handoff said.
