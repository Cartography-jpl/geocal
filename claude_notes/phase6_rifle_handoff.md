# Phase 6 end of phase: the rifle run

Written 2026-11-18 on frenchpeas, for whoever runs this on rifle (Mike, or a Claude session there). Phase 6
replaced SWIG with nanobind. The frenchpeas half of the end of phase checks passed (progress log,
"2026-11-18: Phase 6 end of phase checks, frenchpeas"). This run covers what only rifle can check: MSP, ISIS,
MSPI-Shared/AirMSPI and the JPL data. The plan's list is under "End of phase" in Phase 6 of
`claude_notes/cpp_modernization_and_library_plan.md`.

## Where things are on rifle

| | |
|---|---|
| geocal source | `/ssdata/smyth/geocal-repo` (branch `develop_2_0`) |
| build with MSP, ISIS, JPL data | `/ldata/smyth/geocal-build/build-pixi` (also the pixi env) |
| build with MSPI-Shared | `/ldata/smyth/geocal-build/build-mspi-shared` (installs to its own `inst/`) |
| ECOSTRESS source | `/ldata/smyth/ecostress-level1` (branch `geocal_2.0`) |
| SWIG baselines to compare with | `/ldata/smyth/geocal-build/phase5_baseline/`: `rifle_pytest.xml`, `rifle_mspi_shared_pytest.xml`, `rifle_isis_manual.xml` |

Rules for the whole run:

* Keep `LD_LIBRARY_PATH` unset. On rifle it pulls `/opt/afids_support` libraries in next to the env's.
* Work inside `pixi run` (or `pixi shell`) in `build-pixi`.
* Don't push anything. Work comes back to frenchpeas by a pull on frenchpeas.
* If code has to change, commit it on rifle (`develop_2_0`, and ECOSTRESS `geocal_2.0` if needed), and say so
  in the results. Frenchpeas merges it.
* `make install` is never parallel.

## 1. Before pulling: convert the shelf `sba_test.py` reads

Step 6 removed the sqlite shelf (`SQLiteShelf`, `file.db:key` names). `python/tests/unit/sba_test.py` now reads
`tp_data_tpcol.xml`. Rifle's installed code is from before step 6 and can still read the `.db` file, so convert
the shelf **before** the pull:

```
cd /ldata/smyth/geocal-build/build-pixi
pixi run python -c 'from geocal import *; d="/data/smyth/MSPI-Ground/scripts_test/2013-01-31/sba/AirMSPI_ER2_CA-Mojave_SBA_20130131_211051-1_V010-test1-direct"; write_shelve(d + "/tp_data_tpcol.xml", read_shelve(d + "/tp_data.db:tpcol"))'
```

Check that `tp_data_tpcol.xml` exists afterwards. If the pull has already happened, build an older checkout
(`swig-final`, `geocal-build/build-swig-final`) and convert with that. To use that build, set
`PYTHONPATH=$PWD/inst/lib/python3.14/site-packages LD_PRELOAD=$PWD/inst/lib/libgeocal.so.0` inside `pixi run`
in `build-pixi`.

## 2. Pull

* geocal `develop_2_0` from frenchpeas, up to at least `7edae867` (the log entry for the frenchpeas checks).
* ECOSTRESS `geocal_2.0` from frenchpeas, if rifle doesn't have `eb9f34b` yet (`git log -1 eb9f34b` there).

## 3. Update the env and reinstall

The new lock removes `swig` and `afids-development-tools` and pins Perl.

```
make -C /ssdata/smyth/geocal-repo/env update-env     # updates build-pixi's env
cd /ldata/smyth/geocal-build/build-pixi
pixi run make install                                # needed: update-env drops the editable geocal (CLAUDE.md gotcha 9)
```

Check that `pixi list | grep -i swig` prints nothing.

## 4. Reconfigure both builds without `--without-swig`

Step 9 removed SWIG, so the option is gone. Rerun configure with each build's own options and without that
flag. Each build's options are in `./config.status --config`.

* `build-pixi`: `--with-msp` and its usual options.
* `build-mspi-shared`: `--with-msp --with-mspi-shared=/home/smyth/Local/MSPI-Shared/install` and its usual
  options.

Watch for leaked flags. On frenchpeas, two builds' saved configure lines had another env's `-isystem`/`-L` paths
in `CFLAGS`/`LDFLAGS` (from a reconfigure run inside the wrong env). If `config.status --config` lists
`CC`/`CFLAGS`/`LDFLAGS` with paths from another env, leave those out and let the env's activation set them.

## 5. The checks

Logs go in `/ldata/smyth/geocal-build/phase6/` (make it).

### build-pixi (MSP, ISIS, JPL data)

1. `script/check_all.sh --clean build-pixi` from `/ldata/smyth/geocal-build`, inside `pixi run`. It runs build,
   C++ check, warnings, golden, ECOSTRESS archives, format, engine names and lint. Expect:
   * 214/214 C++ tests;
   * ECOSTRESS "9 ok, 0 failed, 0 skipped";
   * 0 new warnings.

   **`make lint` has never covered the MSP sources** (`lib/Msp/msp.cc`, `msp_nb.cc`). Step 10 turned on
   `modernize-avoid-c-arrays`, `performance-unnecessary-value-param` and `modernize-pass-by-value` and fixed
   every finding on frenchpeas, so findings in MSP code are likely. Fix them in the code, the way step 10 did:
   `std::array`, `.data()` for C library buffers, and `as_c_array` from `geocal_matrix.h` where a C array type
   is needed. Don't add `NOLINT`.

   Also fix review pass 2's §3.15 in `lib/Msp/msp_nb.cc` (`claude_notes/code_review_pass2_2026-11-18.md`; only
   rifle compiles it):
   * `to_numpy` leaks `data` if making the capsule throws. Hold it in a `unique_ptr` until the capsule has it,
     as `cxx_python_rules/nanobind/blitz_array.h` does.
   * The C array `size_t shape[N]` becomes a `std::array`.
   * A rank above 2 silently takes the rank 2 branch: add `static_assert(N <= 2)`.
   * The `(int)v.shape(0)` C casts become `static_cast`.
2. `make install`, then `make installcheck PYTEST_EXTRAFLAGS="--junitxml=../phase6/rifle_pytest.xml -rA"`.
3. Compare with the SWIG baseline:
   ```
   python /ssdata/smyth/geocal-repo/script/compare_pytest.py \
     --expected /ssdata/smyth/geocal-repo/script/phase6_pytest_expected.txt \
     ../phase5_baseline/rifle_pytest.xml ../phase6/rifle_pytest.xml > ../phase6/rifle_compare.txt
   ```
   It should report nothing "Unexpected, bad". Step 4's rifle run had 1951 passed, 0 failed. There are more
   tests now.
4. The MSP module, `msp_cxx`:
   * The MSP-using tests should pass. Step 5 had 72 passed, 7 skipped, 3 xfailed.
   * Run the guard variable check, `nm -C <path of _msp_cxx.so> | grep ' u guard'`. Step 5 found one, a
     libstdc++ `std::format` one, which is fine.
   * Check that `make install` removed the old SWIG `msp_swig/` directory from the env's site-packages.
5. ISIS, with the cubes: `pytest --run-manual --run-long` over the 7 ISIS test files, as in the baseline run (the file list is in that run's
   command, `phase5_baseline/rifle_isis_manual.log`, and the step 4 run in the progress log)
   (`ISISDATA` default; `lro/kernels` there is a link to Tom's kernels). Compare with
   `../phase5_baseline/rifle_isis_manual.xml`. Expect 48 passed, 3 skipped, 0 failed. The run takes about
   25 minutes, so don't run it under a 10 minute time limit.
6. `cd /ssdata/smyth/geocal-repo/python && make mypy`. It is clean on frenchpeas, which has no MSP.
   `msp_cxx` has no `.pyi` stub yet (left open since step 5). If mypy complains about it, that is the reason.
   Note it, or add the stub.

### build-mspi-shared (AirMSPI)

1. `script/check_all.sh --clean build-mspi-shared`. MSPI-Shared's own headers give warnings. If they come up as
   new, compare them with the previous run's list rather than fixing MSPI-Shared.
2. `make install`, then the Python tests with its preload:
   ```
   PYTHONPATH=$PWD/inst/lib/python3.14/site-packages LD_PRELOAD=$PWD/inst/lib/libgeocal.so.0 \
     pytest -n 10 -rA --junitxml=../phase6/rifle_mspi_shared_pytest.xml /ssdata/smyth/geocal-repo/python/tests
   ```
   Compare with `../phase5_baseline/rifle_mspi_shared_pytest.xml` as above. The baseline has 3 known failures
   from the `LD_PRELOAD` (`misc_test.py` `run_tee*` x2, `job_database_check_and_run_test.py`): `/bin/sh`
   children print a `libtinfo` message. Those are expected, and they pass in build-pixi.
3. **`airmspi_dem` has never run past its first step.** Run
   `pytest --run-long python/tests/bintest/airmspi_dem_test.py` (same preload). This is the first full run of it.
   Step 7 removed its #59 xfail, so a failure here is a finding to report, not a known failure.

## 6. What to send back

* The commits rifle made, if any, with their hashes.
* For each check: pass/fail and the numbers (passed, failed, skipped), and the `compare_pytest` "Unexpected"
  sections.
* The lint findings in the MSP/MSPI-Shared sources and how they were fixed.
* Anything that needed a workaround or was skipped, and why.

Logs: `/ldata/smyth/geocal-build/phase6/` on rifle.

After this run, frenchpeas pulls rifle's commits. Then come the `nanobind-1` tag, the plan review (§0.12),
§11's rows and review pass 2.
