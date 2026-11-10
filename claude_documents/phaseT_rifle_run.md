# Phase T: what to run on rifle

**Date:** 2026-11-09. Part of `test_expansion_plan.md` (T1 rifle baseline, T7 rifle measurement, and checking the
tests that frenchpeas can't run). Rifle has MSP, ISIS, MSPI-Shared, the Mars kernels and `/raid`, which frenchpeas
lacks. Paths: source `/ssdata/smyth/geocal-repo`, build and env `/ldata/smyth/geocal-build/build-pixi` (CLAUDE.md
table).

## 1. Update

```bash
cd /ssdata/smyth/geocal-repo
git checkout develop_2_0
git pull <frenchpeas> develop_2_0      # rifle pulls from frenchpeas (JPL machines can ssh out, not in)
```

The env gained `gcovr` (`env/linux/pixi.toml`). Update the env the usual way for rifle (`make update-env` with the
rifle `ENV_DIR`/MSP settings), then, because that drops the editable `geocal` (CLAUDE.md gotcha 9):

```bash
cd /ldata/smyth/geocal-build/build-pixi
pixi shell
make -j 20 all && make -j 20 geocal_test_all && make install
```

`PaintClass` was removed. If `import geocal` fails with `cannot import name '_paint_class'`, delete the stale
installed `$CONDA_PREFIX/lib/python3*/site-packages/geocal_swig/paint_class.py` (`make install` doesn't remove a
deleted module's file).

## 2. Normal test runs (the tests frenchpeas skips)

```bash
./geocal_test_all 2>&1 | tail -3 > ~/phaseT_rifle_cpp.txt
cd python
pytest -n 20 --run-long -rfEsxX tests > ~/phaseT_rifle_py.txt 2>&1
```

Expected on frenchpeas: C++ "32 failures are detected (32 failures are expected)"; Python no failures, 21 xfailed.
On rifle, look for:

* **failures**: tests written on frenchpeas that only run on rifle, never run before. Most likely candidates: the
  MSP ones in `geocal_nitf_rsm_test.py` (`test_bowtie_multi_poly` was unskipped and made `long_test`),
  `msp_check_test.py`, `sba_test.py` (now `skipif` on the data path), `job_database_test.py::test_abcd*`,
  `tie_point_collect_picmtch_test.py` Mars tests, `spice_igc_test.py`, `pds_label_test.py::test_pds_label_isis`, and
  the program tests `mars_generate_rsm_test.py`, `pomm_generate_model_test.py`, `airmspi_dem_test.py`.
* **XPASS** (`-rX`): non-strict xfails the skips agent added without being able to run them:
  `geocal_nitf_rsm_test.py` `test_rsm_grid_with_msp`, `test_rsm_ms_rp_with_msp`, `test_rsm_rp_cgrid_with_msp`,
  `test_rsm_sample_file_e`, and `geocal_nitf_snip_test.py::test_snip_create`. An XPASS means the xfail should go.
* **skips** (`-rs`): what still skips on rifle, and why.
* The known frenchpeas-only `picmtch5` installcheck issue doesn't apply (this runs `pytest` from `python/`).

Also worth a look on rifle, changed on frenchpeas without data to run them (2026-11-09, the `.db` shelve removal):
`tests/bintest/airmspi_dem_test.py` (now expects `airmspi_dem_out/dem.bin`), and if convenient one run of the VICAR
procs `pair_ortho.pdf`/`pair_ortho2.pdf` (their `dbfile` parameter became `dbdir`, a directory of `.xml`/`.bin`
files). `FutureWarning`s about the sqlite shelve in the output should only come from `sqlite_shelf_test.py`,
`shelve_dir_test.py` and `shelve_igccol_test.py`.

## 3. Coverage

```bash
cd /ldata/smyth/geocal-build/build-pixi
make coverage COVERAGE_FLAGS="-j 20"     # builds ../build-coverage (about 11 GB), about 1 hour
cp ../build-coverage/coverage/summary.md ~/phaseT_rifle_coverage_summary.md
```

On rifle `script/coverage.sh` should also compile `lib/Msp` and the `HAVE_MSPI_SHARED` code (AirMSPI), which
frenchpeas never builds. If it fails, send `../build-coverage/coverage/cpp_test.log` and `python_test.log` (the
last 100 lines of each).

## 4. Send back

`~/phaseT_rifle_cpp.txt`, `~/phaseT_rifle_py.txt` and `~/phaseT_rifle_coverage_summary.md` (copy them into
`claude_documents/` on frenchpeas, or paste them). Those give the rifle numbers for §3/§4.1 of
`test_expansion_plan.md` and the list of tests to fix.
