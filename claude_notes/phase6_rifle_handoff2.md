# Phase 6: the second rifle run (after review pass 2's fixes)

Written 2026-11-18 on frenchpeas, for whoever runs this on rifle (Mike, or a Claude session there).

The first rifle run (`phase6_rifle_results.md`, merged on frenchpeas as `7ca9870b`) tested the tree before review
pass 2's fixes. Those fixes (R0–R8, `claude_notes/code_review_pass2_2026-11-18.md` §8) changed the rules library,
about 25 library classes and the python programs in `bin/`. This run checks them where only rifle can: MSP, ISIS,
MSPI-Shared/AirMSPI and the JPL data. It also finishes the two items the first run left.

The paths, the rules for the run and the commands are the same as in `phase6_rifle_handoff.md`. Read its "Where
things are on rifle" and "Rules for the whole run" first. In short:
* keep `LD_LIBRARY_PATH` unset;
* work inside `pixi run` in `build-pixi`;
* don't push anything;
* commit code changes on rifle;
* `make install` is never parallel.

This run needs no env update and no reconfigure: the lock has not changed since the first run.

## 1. Pull

* geocal `develop_2_0` from frenchpeas, up to at least the commit with the re-review's log entry (2026-11-19):
  it has review pass 2's fixes and those of its re-review (`code_review_pass2_rereview_2026-11-18.md` §8).
* Optional: `maintain_1.28` from frenchpeas, which brings backport batches 4 (`10e2f0de`) and 5 (`4a3ba257`). It only needs a build
  and test if Mike wants batch 4 checked on rifle.

## 2. Fix review pass 2's §3.15 in `lib/Msp/msp_nb.cc` (only rifle compiles it)

The first run didn't do this. In `to_numpy`:
* `to_numpy` leaks `data` if making the capsule throws. Hold it in a `std::unique_ptr` until the capsule owns it,
  as `cxx_python_rules/nanobind/blitz_array.h` does.
* The C array `size_t shape[N]` becomes a `std::array`.
* A rank above 2 silently takes the rank 2 branch: add `static_assert(N <= 2)`.
* The `(int)v.shape(0)` C casts become `static_cast`.

Also, from the re-review of pass 2 (`code_review_pass2_rereview_2026-11-18.md` §4.3, §4.4): the `Msp` class
(`nb::class_<Msp> c(m, "Msp", doc())`) is the one bound class without `nb::dynamic_attr()` and
`nb::is_weak_referenceable()`; add both, as every other class without a nanobind base now has. And the re-review's
fixes changed the rules library (`cxx_python_rules/nanobind/`: float arrays don't convert to integer ones, the
override macros, read only `std::array` returns), so check that `msp_nb.cc` still compiles and its tests pass.

Then run `make format` on the file. Commit it on rifle.

## 3. build-pixi (MSP, ISIS, JPL data)

1. Run `script/check_all.sh --clean build-pixi`. Expect 214/214, ECOSTRESS 9 ok, and lint ok, including
   `msp_nb.cc` after step 2.
2. Run `make install`.
3. Run the python tests as plain `pytest`, from `python/`, not through `make installcheck`. installcheck
   overrides `MARS_KERNEL`/`ELEV_ROOT` and skips 10 tests on rifle (`phase6_rifle_results.md` finding 1).
   ```
   cd /ssdata/smyth/geocal-repo/python
   pytest -n 10 -rA --junitxml=/ldata/smyth/geocal-build/phase6/rifle2_pytest.xml tests
   python ../script/compare_pytest.py --expected ../script/phase6_pytest_expected.txt \
     /ldata/smyth/geocal-build/phase5_baseline/rifle_pytest.xml \
     /ldata/smyth/geocal-build/phase6/rifle2_pytest.xml
   ```
   The new tests (`review_pass2_test.py` and the two new bintests) have entries in the expected file.
4. Run the ISIS tests with `--run-manual --run-long`, the same 7 files as the first run. That run had 48 passed
   and 3 skipped.
5. Run `make mypy` in `python/`. It now also checks the 46 programs in `bin/`.

## 4. build-mspi-shared (AirMSPI)

1. Run `script/check_all.sh --clean --update-baseline build-mspi-shared`. The build has no warnings baseline
   yet (first run, finding 3). The baseline should hold only MSPI-Shared's own header warnings (about 66), and
   none in `air_mspi_l1b1.cc`. Commit `script/check_all_baseline/build-mspi-shared_warnings.txt`.
2. Run `make install`, then the python tests with the preload, as in the first handoff, writing
   `rifle2_mspi_shared_pytest.xml`. Compare with `phase5_baseline/rifle_mspi_shared_pytest.xml`. The baseline's
   3 known `LD_PRELOAD` failures are expected.
3. Run `airmspi_dem_test.py --run-long` (it passed in the first run, in 10 min 37 s).

## 5. What to send back

Write it to `claude_notes/phase6_rifle_results2.md` and commit it on rifle. Include:
* the commits rifle made, with their hashes;
* for each check, pass or fail with the numbers, and the `compare_pytest` "Unexpected" sections;
* anything that needed a workaround or was skipped, and why.

After this run, frenchpeas pulls rifle's commits. Then the Fable session does the re-review (plan §5 "Review
passes", 2), followed by the `nanobind-1` tag and the plan review (§0.12).
