# The fourth rifle run (after Phase 10 fix plan 1)

Written 2026-11-19 on frenchpeas, for whoever runs this on rifle (Mike, or a Claude session there).

The third rifle run (`phase6_rifle_results3.md`) was clean, and `nanobind-1` was tagged after it. Since then, Phase
10's first fix batch (`claude_notes/bug_hunt_fix_plan_1.md`, findings 1 to 18 and 20; commits `dfa66d98` to the one
that adds this file) changed about 40 library files, a few bindings, the rules library (`exception_pickle`) and the
tests. This short run checks it where only rifle can: MSP (`IgcMsp`), AirMSPI (`--with-mspi-shared`), and the JPL
data.

The paths and rules are the same as in `phase6_rifle_handoff.md`. Read its "Where things are on rifle" and "Rules
for the whole run" first. In short:
* keep `LD_LIBRARY_PATH` unset;
* work inside `pixi run` in `build-pixi`;
* don't push anything;
* `make install` is never parallel;
* pass `-p no:randomly` to pytest, so the order is the file order, as in the earlier runs.

The env has not changed since the third run, so no `update-env` this time.

## 1. Pull

geocal `develop_2_0` from frenchpeas, up to at least the commit that adds this file.

## 2. What is new for rifle to check

* `python/tests/unit/igc_msp_test.py::test_igc_msp_ground_coordinate_dem` (finding 20): `IgcMsp.ground_coordinate`
  now uses the DEM it is given. It needs MSP, so it has only ever been skipped. If it fails, look at whether
  `SimpleDem(100)` gives the RPC's point at height 100 through MSP.
* `lib/Mspi/air_mspi_igc_collection_test.cc`, the new `subset` case (finding 15): `AirMspiIgcCollection::subset` with
  an index outside the collection now throws (the exception was built and never thrown). It compiles only with
  `HAVE_MSPI_SHARED`, so frenchpeas has never compiled its body.
* The new C++ suite `ellipsoid_intersect_check`, and new cases in `pos_export_orbit`, `ccorr_matcher`,
  `raster_image`, `map_info`, `rsm_grid` and `material_detect`. On frenchpeas: 215/215 in build-pixi and asan.
* `python/tests/unit/bug_hunt_fix1_test.py`: 41 passed, 2 skipped on frenchpeas (the 2 are deliberate:
  observer below the surface).

## 3. build-pixi (MSP, ISIS, JPL data)

1. Run `script/check_all.sh --clean build-pixi`. Expect 215/215 C++ tests (one new suite), ECOSTRESS 9 ok, and lint
   clean.
2. Run `make install`.
3. Run the python tests as plain `pytest -p no:randomly` from `python/`, as before, writing `rifle4_pytest.xml`.
   Compare with `phase5_baseline/rifle_pytest.xml` using `script/phase6_pytest_expected.txt`. The new tests have
   entries there (`bug_hunt_fix1_test` and the `IgcMsp` DEM test).
4. Run `make mypy` in `python/`.

The ISIS `--run-manual` tests don't need running. The fix batch's only ISIS item (finding 20's
`min_height`/`max_height` in `isis_to_igc.py`) turned out to need no change (fix plan §8).

## 4. build-mspi-shared (AirMSPI)

1. Run `script/check_all.sh --clean build-mspi-shared`. Expect the new `subset` case to pass, and the warnings
   step to say 0 new.
2. Run `make install`, then the python tests with the preload, as before, writing `rifle4_mspi_shared_pytest.xml`.
   Compare as before. The 3 known preload failures are expected.

## 5. What to send back

Write it to `claude_notes/phase6_rifle_results4.md` and commit it on rifle, with any fixes. Include:
* the commits, with their hashes;
* each check's numbers and the `compare_pytest` "Unexpected" sections;
* whether `test_igc_msp_ground_coordinate_dem` and the AirMSPI `subset` case ran and passed (not skipped);
* anything skipped or worked around.

Frenchpeas then merges the `rifle` branch and goes on to the backport of batch 6 (fix plan C8).
