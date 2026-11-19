# Phase 6 end of phase: the rifle run, results

Run on rifle 2026-11-18 (a Claude session with Mike), following `phase6_rifle_handoff.md`. Logs:
`/ldata/smyth/geocal-build/phase6/`. Nothing is pushed or committed: the one code change (`lib/Mspi/air_mspi_l1b1.cc`, below) is staged in
`/ssdata/smyth/geocal-repo` for Mike to commit.

## Findings the frenchpeas session should know about

### 1. `make installcheck` skips 9 Mars/SPICE tests and `pickle_test::test_srtm` on rifle (environment, not code)

First `compare_pytest` run (via `make installcheck`) reported 10 passed -> skipped: `mars_igc_test` (5),
`spice_camera_test::test_ctx1_camera` and `test_hrsc_camera`, `pds_label_test::test_spice_kernel_by_time_binary`,
and `pickle_test::test_srtm`.

* Cause: `installcheck` runs `setup_afids_data.sh` and `setup_spice` (`python/python.am`) before pytest, and they
  override the env's own activation settings:
  * `MARS_KERNEL` becomes `unit_test_data/mars_kernel`, a 108 KB subset (13 files, no `kernel.json`, no binary
    kernels), so the `require_*` markers in `tests/fixtures/require_check.py` skip.
  * `ELEV_ROOT` becomes `<env>/data/srtmL2_filled`, which build-pixi's env doesn't have (its `data/` is not the
    full AFIDS data; configure's `--with-afids-data` found `<env>/data`). The env's activation uses
    `/opt/afids/data/srtmL2_filled`, which exists.
* Real kernels used: `/opt/afids/data/mars_kernel` (-> `/raid26/mars_kernel`). The tests open about 34 files
  (about 1.5 GB: CKs of 203 and 232 MB, `mar097.bsp` 449 MB, SPKs of 43 to 197 MB), too big to put in
  `unit_test_data`.
* The Phase 5 SWIG baseline was run as plain `pytest` from `python/` (its rootdir is `.../python/tests`), which uses
  the env's activation settings, so it passed these. The handoff said `make installcheck`, a different path.
* What was tried and dropped: a `python.am` change that exports `MARS_KERNEL`/`ELEV_ROOT` from `/opt/afids/data`
  when present. It fixed both (1961 passed, 0 unexpected skips except SRTM, then SRTM too), but Mike preferred not to
  hardcode `/opt/afids` paths in `python.am`, so it was reverted (and the `Makefile.in` it regenerated).
  There is no configure option for either variable (`--with-afids-data` only sets `AFIDS_DATA`).
* Used instead: the comparison was run as plain `pytest -n 10 -rA --junitxml=... tests` from `python/` inside
  `pixi run`, like the baseline. Result: no "Unexpected, bad".
* Note for later runs on rifle: `make installcheck` shows these 10 skips there. Run plain `pytest` from `python/`
  for a baseline comparison.

### 2. `lib/Mspi/air_mspi_l1b1.cc` had never been linted: 12 lint errors, fixed (staged)

`make lint` in build-mspi-shared failed on `air_mspi_l1b1.cc` (12 errors, none elsewhere: `bugprone-narrowing-conversions`
x8, `performance-inefficient-vector-operation`, `modernize-make-shared`, `bugprone-use-after-move`,
`modernize-use-using`, `cppcoreguidelines-pro-type-member-init` x2). The gcc build had `-Wconversion`,
`-Wold-style-cast`, `-Wshadow` and `-Wsign-conversion` warnings on the same lines. Fixes, no NOLINT:

* `std::make_shared<L1B1Reader>(fname)` in `l1b1_reader()`.
* The constructor used `Fname` after `std::move`: now `fname`.
* `typedef ... index` (which also shadowed `AirMspiL1b1File::index`) is `using tindex = ...`, and the two
  `std::array<tindex, 2>` are value initialized.
* `static_cast` for the `size_t` -> `ptrdiff_t` and `ptrdiff_t` -> `int` conversions (the MSPI-Shared reader takes
  `int`), the C cast in `read_tile` is gone (it uses `boost::multi_array<float, 2>::index`), and `time()` reserves
  `tlist`.
* `clang-format` run on the file. After: `make -j 20 all` no warnings on the file, `make format-check` ok,
  `make lint` exit 0.

### 3. `check_all.sh` warnings step has no baseline for build-mspi-shared

The step fails with "no baseline script/check_all_baseline/build-mspi-shared_warnings.txt". The build has 75
warnings before the fix: 66 in MSPI-Shared's own headers (`hdf4_meta.h` 18, `l1b1_reader.h` 16, `field_map.h` 16,
`hdf5_meta.h` 14, `exception.h` 2) and 9 in `air_mspi_l1b1.cc` (fixed). A baseline file needs
`check_all.sh --clean --update-baseline build-mspi-shared` (not done: it is a repo change).

## Step 1 (sba shelf): not applicable
`sba_test.py` needs `/data/smyth/MSPI-Ground/scripts_test/2013-01-31/sba/...test1-direct/`. `/data` does not exist
on rifle (and `/ldata/smyth/MSPI-Ground` has no such directory), so those tests skip, as in the SWIG baseline.
The shelf was not converted. The pull had already been done.

## build-pixi (MSP, ISIS, JPL data), `--clean`, inside `pixi run`

* `script/check_all.sh --clean build-pixi`: build ok, **214/214 C++ tests**, warnings 0 findings (0 new), golden ok,
  ECOSTRESS **9 ok, 0 failed, 0 skipped**, format ok, engine-names ok, **lint ok**. No lint findings in
  `lib/Msp/msp.cc` or `msp_nb.cc`.
* Env: `make update-env` ok (`pixi list | grep -i swig` prints nothing now). `make install` ok.
  build-pixi's configure line had no `--without-swig` already, and no leaked flags, so it was not reconfigured.
* pytest: **1962 passed, 198 skipped, 3 xfailed, 0 failed** (plain `pytest -n 10` from `python/`). `compare_pytest`:
  no "Unexpected, bad"; 520 expected changes. (Via `make installcheck`: 1953 passed, 207 skipped, see finding 1.)
* MSP: `nm -C _msp_cxx.so | grep ' u guard'` gives one, the libstdc++ `std::format` one, as in step 5. `make install`
  left no `msp_swig/` in the env.
* ISIS `--run-manual --run-long`, 7 files: **48 passed, 3 skipped, 0 failed** (37 min), same as the baseline. The skips:
  HRSC `spiceinit`, LRO NAC CDR import, `tom_problem.cub`.
* `make mypy` in `python/`: **clean** (74 files). `msp_cxx` produced no complaint.

## build-mspi-shared (AirMSPI)

* Reconfigured without `--without-swig` (its saved line had it), with `--prefix=.../build-mspi-shared/inst
  --without-documentation --with-msp=... --with-mspi-shared=...`, leaving out the saved `CC/CFLAGS/LDFLAGS` (the env
  sets them).
* `check_all.sh --clean build-mspi-shared`: build ok, check ok, golden ok, ECOSTRESS 9 ok / 0 failed / 0 skipped,
  engine-names ok. Warnings step: no baseline (finding 3). Lint: failed on `air_mspi_l1b1.cc` (finding 2), now fixed.
* pytest with the preload: **1974 passed, 3 failed, 183 skipped, 3 xfailed**. The 3 failures are the baseline's:
  `misc_test.py::test_run_tee_file_and_multiline`, `test_run_tee_failure`,
  `job_database_check_and_run_test.py::test_job_database_check_and_run`. `compare_pytest`: no "Unexpected, bad".
* **`airmspi_dem_test.py --run-long`: 1 passed (10 min 37 s).** First full run of it; it passes.

## Commits and staged changes

None committed. Staged for Mike: `lib/Mspi/air_mspi_l1b1.cc`. Untracked: this file.

## Skipped or not done

* Step 1 (sba shelf conversion): data not on rifle (above).
* `check_all_baseline/build-mspi-shared_warnings.txt`: not created (finding 3).
* No `msp_cxx` `.pyi` stub was added (mypy did not need it).

Logs: `/ldata/smyth/geocal-build/phase6/`.
