# Rifle session, December 2026 (fix plan 2 §16)

Started 2026-11-30 at `cf253627c`, Sonnet. Plan: `bug_hunt_fix_plan_2.md` §16 and `phase10_rifle_brief.md`.
Logs in `/ldata/smyth/geocal-build/build-pixi/*_p16.log`. Update after each step.

## WHERE TO RESUME (written 2026-11-30, session ended at the token limit; nothing uncommitted except as noted)
Done: build-pixi all/check/install/installcheck; build-mspi-shared all/check/install/pytest; step 4 MSP rechecks;
71/157/139 reruns (unchanged); item B closed (stale VICAR plugin, to update in the env: `hb0f4dca_3`).
Open, in order:
1. **Rerun `copernicus_dem` after install** passed (expected value 2.5585, committed). Nothing else needed.
2. **Update the VICAR GDAL plugin in the pixi env** to `vicar-gdalplugin 1.14 hb0f4dca_3` (maintainer; gotchas 9 and 11), then
   `test_f84_gdal_vicar_write_error` passes in both builds.
3. **Item 6 (F14 T5, `env_compare.sh`)**: needs the previous env at the current geocal. `build-newest` has no eigen and an
   automake 1.17 configure. Recommended: copy `build-newest` to a scratch dir, `pixi add eigen` there with the lock held,
   reconfigure and build (`build-newest/run_p16.sh` has the automake overrides), then
   `GEOCAL_BUILD_ROOT=/ldata/smyth/geocal-build script/bug_hunt/env_compare.sh <old> build-pixi <out>`. The first run
   (`build-pixi/p16_envcmp.log`) is NOT valid (different geocal commits). Also run `build-newest`'s own tests after.
4. **Brief item 5** (1.28 against 2.0 pipelines): no 1.28 install on rifle; `build-swig-final` is the nearest. Not started.
5. **AirMSPI classes under the thread sanitizer** (`build-tsan` has no env: needs building). Not started.
6. **Not run, decided**: MAIA and OCO-3 (MAIA env has geocal 1.x; oco3-level1 is a skeleton), brief item 4 (needs
   ECOSTRESS python ported to nanobind). Revisit when those exist.
7. **After the 206/208 orders, 71/157 and 139 fixes land in code**: rerun `0206_intord.py`, `rsm_fit_msp_compare.py`
   (grid should go from 0.16 m to ~4 mm), `0214_071_subset.py` on hirise/lnac/ctx, `0215_157_kernels.py`, `0212_139_*.py`.
8. ~~Not traced: MSP's "fullr number is out of range"~~ Closed 2026-11-30: MSP warns about RSMIDA FULLR/FULLC/MINR/MAXR/MINC/MAXC while loading, even for NGA's own files, and ignores them (finding 107, `bug_hunt_findings_rifle.md`). Not a geocal problem.
Logs: `/ldata/smyth/geocal-build/build-pixi/p16_*.log`, `p16_msp/`; `build-mspi-shared/p16_*`.

## Steps
1. [x] build-pixi: make all (`make_all_p16.log`, exit 0)
2. [x] make check 223/224 (copernicus expectation fixed, recheck pending), install ok, installcheck 2512 pass, 1 fail (item B)
3. [x] build-mspi-shared: all, check 224/224, install ok, pytest 2533 pass / 4 fail (explained)
4. [x] MSP rechecks (206 open until orders 1-3 land; see Step 4)
5. [ ] 71/157 real cubes (0214, 0215); 139 MSPI; MAIA, OCO-3
6. [ ] brief items 4-6, TSAN AirMSPI

## Results
Step 1 ok. Step 2: `make check` 223 of 224 pass (`make_check_p16.log`); `make install` ok.
**Open item A:** `copernicus_dem/near_dateline` (`lib/CartLab/copernicus_dem_test.cc:34`) fails, also after install:
`height_reference_surface(Geodetic(70, 179.99))` is 2.5585, test expects 2.56005 (0.06%; tolerance 1e-4 %). Needs the
Copernicus tiles (`AFIDS_COPERNICUS_DEM`), so frenchpeas never ran it.
**Decided (maintainer): update the expected value to 2.5585** (done in `copernicus_dem_test.cc`; rebuild and recheck after installcheck). Probably the Phase 11 P4 (D2, `32551acea`) pixel
convention / edge interpolation change; not yet confirmed. Decide: update the expectation or fix. Not changed.

Step 2 installcheck (`installcheck_p16.log`): 2512 passed, 210 skipped, 39 xfailed, **1 failed**.
**Open item B:** `bug_hunt_p02_test.py::test_f84_gdal_vicar_write_error` (passes on frenchpeas). With a 4096 byte file
size limit, `GdalRasterImage("fd_g.img","VICAR",...)` write + close raises the RuntimeError ("Writing failed for GDAL
file fd_g.img: Call to zvwritw failed", so geocal's side is right), and then the process aborts (exit 134):
`terminate called after throwing an instance of 'VicarGdal::VicarException'`, with a garbage `what()` (dangling
string), so the test's `subprocess.run(text=True)` dies with `UnicodeDecodeError`. An uncaught exception from the VICAR
GDAL plugin (destructor or exit time) on rifle's env; not investigated further. Repro: `/tmp/f84/t.py`. To do: find
whether it is at `close()`/`del` or at exit, and whether frenchpeas's plugin build differs. Not fixed.

Item B, plugin check (2026-11-30): build-pixi has `vicar-gdalplugin 1.14 hac6b8dd_0` and `vicar 1.14 hb0f4dca_2`; the
local channel (`/home/smyth/Local/afids-conda-package/afids-conda-channel`) has newer builds (`vicar-gdalplugin`
`_1`, `_2`, `_3` incl. `h7796b38_3`; `vicar` `_3`, `_4`). The plugin loads from the env's `gdalplugins`, links the env's
GDAL 3.13.3. Possibly stale; to try later: the newer plugin (an env update: gotchas 9 and 11 apply, so on a copy or
with the procedure). Not changed.

Step 3 (`build-mspi-shared`, logs `p16_*.log`, scripts `run_p16.sh`, `run_p16_py.sh`): make all, check (224 of 224),
install ok. pytest with the preload: 2533 passed, 186 skipped, 39 xfailed, 4 failed: `test_f84_gdal_vicar_write_error`
(item B again) and `misc_test::test_run_tee_file_and_multiline`, `test_run_tee_failure`,
`job_database_check_and_run_test` (the `libtinfo` message from child `/bin/sh` under `LD_PRELOAD`: expected here, they
run in build-pixi, where they passed). The AirMSPI classes' tests ran and passed.

## Step 4: MSP rechecks (logs in `/ldata/smyth/geocal-build/build-pixi/p16_msp/`)
`rsm_samples_compare.py`, all cases (`samples.log`), geocal at `cf253627c`:
* Cases 1 to 3, 5 to 7 read; geocal against MSP: forward max 0.0017 to 0.0055 m (was 2.9 cm before the 201 fix),
  inverse max 7e-7 pixel (case 5: 6.7e-4 pixel). Both differ from the spreadsheets as before (known errors).
* **Item C (closed, not a geocal bug): case 4 (`i_6130d`) can't be read because the file is damaged.** The first
  RSMGGA TRE (file offset 94378246, TRE offset 15855) has four `0x80` bytes inside a run of digits
  (`...938970838\x80\x80\x80\x80264250`). geocal's 202 fix reports it, with a message that says the TRE can't be read
  (the reason text is the utf-8 decode error). MSP refuses the same file too (finding 202's note: "Model needs to be a
  RasterGM model"). So case 4 gives no cubic-grid check; `i_6130e` (case 5) does, and agrees with MSP to 5.5 mm and
  6.7e-4 pixel (case 5 above). Could tell NGA. The reason text could name the byte offset: a small nicety, not done.
* Message "fullr number is out of range" at the end of the log: not yet traced (MSP, case 4 or 7?).

Step 4, `rsm_fit_msp_compare.py` on the Dallas RPC (`fit.log`; the script now fits degree 3 and 2 separately and reports
a refused fit, since D5's pole check now raises for degree 3):
* `rp3` and `ms_rp3`: geocal **refuses the fit** (denominator changes sign: -1.06 to 2.87), the D5 check works on the
  real image (finding 205 / 158 now caught at fit time). Degree 2 (`rp2`, `ms_rp2`): MSP reads them, geocal against MSP
  forward 4 mm, inverse 3e-7 px; against the RPC 5 mm.
* `rp_grid`: forward 4 mm, inverse 0.0025 px against MSP.
* **`grid`: still 0.158 m forward, 0.249 px inverse against MSP (finding 206, not fixed yet).** `0206_intord.py`: INTORD as
  written is still 1; patched to 2 or 3, MSP and geocal agree to 4.5 and 4.1 mm. The 206/208 decision (orders 1 to 3,
  honour on read, write 3) is not in the code at `cf253627c` (P7 hasn't done it). Recheck after it lands: expect 4 mm.
  And this settles "which window MSP uses for an order 2 grid": at 4.5 mm (order 2) vs 4.1 mm (order 3) against geocal's
  cubic, both are close; case 4/5 of NGA's samples (patched orders 2 and 3 both agreed, finding 206) don't separate them.

`rpc_msp_compare.py` on the Dallas RPC (`rpc.log`): forward max 4.3 mm, inverse 3.1e-7 px, no failures (was 5 cm
forward before the 201 fix). The other 7 files of the earlier run (WV2 strips, `rpc.ntf`) not rerun: not needed for the
201 check. **Step 4 summary:** the P7 RSM fixes agree with MSP (201 fixed: mm; 202 clear message, and the one sample
that doesn't read is damaged; D5 refuses degree 3 on the real image; rp, ms and rp_grid agree to mm). Still open:
206 (grid INTORD 1 written; 0.16 m / 0.25 px against MSP) until the 206/208 orders are in the code.
Not yet traced: "fullr number is out of range" (MSP message at the end of `samples.log`).

## Item B closed (2026-11-30): a stale VICAR GDAL plugin, fixed by a newer build in the local channel
* The abort is in the plugin's destructor path: `VicarDataset` -> `VicarRasterBand` -> `~VicarFile` -> `close()`, where the
  failed `zvclose` throws a `VicarException` that the destructor didn't catch (backtrace with gdb, `/tmp/f84/t2.py`).
  geocal itself had already raised its own error correctly.
* The installed `gdal_vicar.so` (md5 f1ac94b1...) is byte-identical to the channel's `vicar-gdalplugin 1.14 hac6b8dd_1`
  (installed as `hac6b8dd_0` in the lock; same file). The plugin's source (`src_cache/vicar-gdalplugin.git`, 2026-11-28
  "Final round of bug fixes") catches the exception in `~VicarFile`; the installed build predates it.
* `vicar-gdalplugin 1.14 hb0f4dca_3` (2026-11-29, built for GDAL 3.13, `libgdal.so.39`): with `GDAL_DRIVER_PATH` pointing
  at a copy of its `gdal_vicar.so` (copy kept in `build-pixi/p16_msp/plugin_hb0f4dca_3/`; the env is **not** changed), the
  repro prints RAISED and exits normally, and all of `bug_hunt_p02_test.py` passes (20 passed, 2 xfailed).
  (`h7796b38_3` is built for GDAL 3.12, `libgdal.so.37`: not usable in this env.)
* **To do for the maintainer:** update the env's plugin to `hb0f4dca_3` (`pixi update vicar-gdalplugin` / `make update-env`,
  with gotchas 9 and 11: `make install` afterwards and the env update procedure). Not done by me. Until then the
  one failure in build-pixi and build-mspi-shared `test_f84_gdal_vicar_write_error` is this.

## Step 5 (partial): 71, 157, 139 on real data at `cf253627c` (logs `p16_msp/071.log`, `157.log`, `139.log`)
* 71 and 157 (a), the line/sample subsets: **unchanged**: HiRISE line subset 832 m, LRO NAC 3374 m (sample subset 3382 m),
  CTX sample subset 1105 m (line subset exact); HiRISE sample subset still raises. The fixes (P15) aren't in the code
  yet, so there is nothing to check; the programs are the check once they are.
* 157 (b), `read_kernel_from_isis`: still drops `$base/kernels/pck/pck00009.tpc` (first entry of `TargetAttitudeShape`) on
  every cube.
* 139: `l1b1_file_name` still `'fake_name'`; `band = b` still doesn't change the time table; band 7 raises, 8 accepted.
  (Also not fixed in code.)

* **MAIA and OCO-3: not run (blocked, needs a decision).** `/home/smyth/Local/maia-misc-tools`'s env
  (`/ldata/smyth/maia-misc-tools/.pixi/envs/default`) has geocal 1.x on python 3.13; `build-pixi` (2.0, python 3.14) lacks
  `netCDF4`, `xarray`, `earthaccess`, `cartopy`. To test MAIA against 2.0 needs either a new pixi env for maia-misc-tools
  with geocal 2.0 built in it (its `geocal_build/build_geocal.sh` does that: own env, `pixi remove geocal`, configure,
  make install) or adding those packages to `build-pixi` (an env change, gotchas 9 and 11). `oco3-level1` is a 2017
  skeleton (no OCO-3 code, detached at `c5d8665`): nothing real to test. Asked the maintainer.

## Step 6 (brief item 4, F4b on a real scene): blocked (2026-11-30)
The scene (`/home/smyth/Local/ecostress-build/build-pixi/end_to_end_test_l1b_geo`, orbit 03663) needs ECOSTRESS's python
(`ecostress.l1b_geo_*`, its camera and igc classes). With geocal 2.0 (`build-pixi`) `import ecostress` from
`/ldata/smyth/ecostress-level1/python` (branch `geocal_2.0`) fails: `ModuleNotFoundError: No module named 'ecostress_swig'`.
That branch has only its C++ library compiled for `ecostress_archive_check` (geocal 2.0 API); its python and bindings are
still SWIG, not ported to nanobind. The ECOSTRESS env (`/ldata/smyth/ecostress-build/build-pixi`) has geocal 20260627
(1.x, python 3.13). So the real chain can't run against 2.0 until ECOSTRESS's python is ported (not this session's work),
or the scene's igc is rebuilt with geocal classes alone (the ECOSTRESS camera and orbit classes are C++ in ecostress).
Decision needed from the maintainer: skip item 4, or rebuild the igc from geocal classes (a generic `QuaternionCamera`
or `ScLookVector` camera standing in for the ECOSTRESS one: not the real chain).

## Step 7 (brief item 6, F14 T5 `env_compare.sh`) started
Maintainer chose: skip MAIA/OCO-3 and item 4 (recorded above as not run), go on to items 5/6. For `env_compare.sh` the
old env is `build-newest` (lock 2026-11-14, GDAL 3.13.3, proj 9.9.0, older gettext, expat 2.9.0, graphviz 13, no eigen
package) and the new is `build-pixi` (lock 2026-11-27). `build-newest` is being rebuilt at the current commit
(`build-newest/run_p16.sh`, `p16_*.log`) so both have the same geocal; then
`GEOCAL_BUILD_ROOT=/ldata/smyth/geocal-build script/bug_hunt/env_compare.sh build-newest build-pixi`.

Step 7 result so far (2026-11-30): **`env_compare.sh` can't compare `build-newest` with `build-pixi` at the same geocal.** The
rebuild of `build-newest` at the current commit fails: (1) it was configured with automake 1.17, the tree now has 1.20
(worked around with `ACLOCAL=aclocal ...` and `PATH` from build-pixi), then (2) `configure: Eigen headers... no`: its env
(lock 2026-11-14) has no `eigen` package (build-pixi has eigen 5.0.1), which geocal needs since the GSL replacement.
A first `env_compare.sh build-newest build-pixi` run (`build-pixi/p16_envcmp.log`) was therefore at *different* geocal
commits and is **not valid**: 976 keys the same, 74 differ, mostly NITF corner lat/lon ~1e-7 relative (VICAR utm gdalinfo),
`proj to_utm 10 180` (zone 0 vs 60), VICAR `translate` tests failing with the stale plugin (item B), numpy 2.4.6 vs 2.5.2.
These need the like-for-like rerun before anyone reads them. Options: `pixi add eigen` in `build-newest` (touches only that
scratch env, not build-pixi), reconfigure, rebuild, rerun.

## Step 7 continued (2026-11-30, later)
Maintainer chose `pixi add eigen` in `build-newest` in place. Done: eigen >=5.0.1 added (lock diff only 9 lines; backups
`build-newest/pixi.lock.before_eigen`, `pixi.toml.before_eigen`). Rebuild started with `build-newest/run_p16.sh`
(status in `build-newest/p16_status.txt`, logs `p16_all.log`, `p16_install.log`). Next: check status, then
`GEOCAL_BUILD_ROOT=/ldata/smyth/geocal-build script/bug_hunt/env_compare.sh build-newest build-pixi <out>`; run build-newest's
own tests too. Not yet verified that the rebuild succeeds.
Rebuild of build-newest needed more than eigen: also `pixi add 'nanobind=3.1.*'` and `mdspan==0.6.1.dev20260223` (done), and
`run_p16.sh` now sets `CONDA_PREFIX` (configure's eigen check needs it) and puts `/tmp/autotools_bin` (symlinks to
build-pixi's autoconf/automake/m4/perl; system autoconf is too old) first on PATH (recreate if /tmp was cleaned). Configure
passes; `make all` was compiling at the time of writing. Check `build-newest/p16_status.txt` ("all 0", "install 0"), then
run `env_compare.sh` as above. Backups of the pre-change pixi.toml/lock: `*.before_eigen`.

## Item B fixed in the env (2026-11-30)
`pixi update vicar-gdalplugin` in build-pixi: `hac6b8dd_0` -> `hb0f4dca_3` (expat dropped as a dependency; lock backup
`build-pixi/pixi.lock.before_vicar_plugin`). `make install` rerun (gotcha 9; `p16_reinstall_plugin.log`, exit 0).
`bug_hunt_p02_test.py`: 20 passed, 2 xfailed, so `test_f84_gdal_vicar_write_error` passes. Open item 2 above is done.
Not done: the full installcheck and the build-mspi-shared env are not rerun; env_compare (item 3) still compares
against build-newest, whose rebuild was in progress.

## Step 7 result: env_compare, like for like (2026-11-30)
`build-newest` rebuilt at the current commit (all 0, install 0) with eigen, nanobind 3.1 and mdspan added, then
`env_compare.sh build-newest build-pixi` (out: `build-pixi/p16_envcmp2/`, log `p16_envcmp2.log`; the script's final compare
steps need build-pixi's python, `compare_rest.txt` is that rerun). build-pixi has the new VICAR plugin (hb0f4dca_3),
build-newest the old one.
* CSPICE numbers: SAME. Program runs: 24 commands, 0 differ. File checks (632, 20 failed): SAME (same failures in both).
* Characterization suite: **the only differences are VICAR**: in build-newest (old plugin) `zvreadw` fails reading
  `vt0.img`, the VICAR `translate`/vrt tiles produce no stats, and `gdalinfo` of VICAR files lacks the corner
  coordinates, RPC metadata (LINE_NUM_COEFF etc.), block info and has differently ordered GCP/projection text (old plugin).
  All of it is the plugin version, not GDAL/PROJ/numpy: the proj, NITF corner and numpy differences of the invalid first run are
  gone (they came from different geocal commits). Nothing else differs, so the env update is explained.
Not run: build-newest's own test suite (not needed for the comparison).

## Item 5: AirMSPI classes under TSan (started 2026-11-30)
New dir `/ldata/smyth/geocal-build/build-tsan-mspi` (the old `build-tsan` has no MSPI-Shared): configured with `cfg.sh`
(build-tsan's flags, `--enable-sanitizers=thread --with-msp --with-mspi-shared=/home/smyth/Local/MSPI-Shared/install
--without-python-bindings`, run inside build-pixi's env), then `make -j 20 geocal_test_all` (`status.txt`, `make.log`). Next: run the
suites `air_mspi_*`, `ground_mspi_*`, `mspi_camera` with `TSAN_OPTIONS=suppressions=.../script/tsan.supp:halt_on_error=1`.
Side effect of the VICAR plugin update: the old plugin build was the only thing pulling `expat` into build-pixi, and
`gdal.pc` has `-lexpat`, so relinking libgeocal failed (`cannot find -lexpat`; found in build-tsan-mspi). Fixed with
`pixi add expat` in build-pixi (`expat >=2.11.0,<3` now in pixi.toml) and `make install` again. The pixi.toml/lock in
`build-pixi` carry both changes.

**Item 5 result (2026-11-30): clean.** `build-tsan-mspi` built (C++ only, no python bindings). All 13 MSPI suites (`ifstream_cs`,
`mspi_config_file`, `mspi_paraxial_transform`, `mspi_camera`, `mspi_gimbal`, `air_mspi_orbit`, `ground_mspi_orbit`,
`ground_mspi_igc`, `air_mspi_file`, `air_mspi_time_table`, `air_mspi_l1b1`, `air_mspi_igc`, `air_mspi_igc_collection`) pass with 0
ThreadSanitizer reports (`TSAN_OPTIONS=halt_on_error=1:second_deadlock_stack=1:suppressions=script/tsan.supp`; logs
`build-tsan-mspi/tsan_<suite>.log`). Caveat: TSan only sees threads the tests start; I did not check which of these
suites run code from several threads, and the python-side AirMSPI use is not covered (no bindings in this build).
Remaining: brief item 5 (1.28 vs 2.0 pipelines; `build-swig-final` has no env, no 1.28 install), and the rechecks (7) that wait on fixes.

## Brief item 5 (1.28 against 2.0): still not run (2026-11-30)
Already done in Phase 10: swig-final against nanobind, 24 program runs, 0 differ (`bug_hunt_findings_rifle.md`, F12 item 5).
A real 1.28 would need more: `build-1.28-mspi/inst` exists (python 3.13, dist-info says geocal **1.26.1**), but its source
worktree `/ldata/smyth/geocal-1.28-wt` is gone (no `python/bin` programs) and `py128.sh` defaults point at frenchpeas paths
(`GEOCAL_128_INSTALL/ENV/SRC`) and needs a python 3.13 pixi env. So it needs a 1.28 checkout and rebuild: a maintainer decision.

## 1.28 environment (started 2026-11-30)
Worktree `/ldata/smyth/geocal-1.28` (git worktree of branch `maintain_1.28`, 1.28 at `8c1797a9f`; remove with
`git worktree remove`). Env `/ldata/smyth/geocal-build/build-1.28` (own `pixi.toml` from build-newest's, python 3.13,
`compilers`, gsl, fftw, swig 4.4, libblitz `_1000`; no lock committed). `build-1.28/build.sh` (run with `pixi run bash`)
configures (`--prefix=build-1.28/inst`, msp, mspi-shared), makes and installs: status in `build-1.28/status.txt`, logs
`configure.log`, `make.log`, `install.log`. Then use `py128.sh` with
`GEOCAL_128_ENV=/ldata/smyth/geocal-build/build-1.28 GEOCAL_128_INSTALL=.../build-1.28/inst GEOCAL_128_SRC=/ldata/smyth/geocal-1.28`.
Also running: `build-pixi/run_final.sh` (installcheck in build-pixi, then `build-mspi-shared` install and pytest with the new
plugin; status `build-pixi/p16b_status.txt`, `build-mspi-shared/p16b_status.txt`... both write `build-pixi/p16b_status.txt` first,
then `build-mspi-shared` part overwrites it with "install"/"pytest" lines).

## MAIA and OCO-3: stay on geocal `maintain_1.28` for now (maintainer decision, 2026-11-30)
MAIA (`maia-misc-tools`) and OCO-3 (`oco3-level1`) are not moved to geocal 2.0 yet; for now they use the `maintain_1.28`
branch. MAIA does need the move later (at least MAIA; its env also lacks netCDF4/xarray/earthaccess/cartopy for a 2.0 env,
see Step 5), but that is a later task. So "MAIA and OCO-3 not run" (open item 6 above) is deferred, not dropped: revisit
when MAIA is ported to 2.0. Until then the 1.28 environment (`build-1.28`, above) is the one to test them with.

## Loose ends and 1.28 progress (2026-11-30, later)
* build-pixi `make installcheck` with the new VICAR plugin and expat: **2513 passed, 210 skipped, 39 xfailed, 0 failed**
  (`installcheck_p16b.log`; `test_f84_gdal_vicar_write_error` now passes). `build-mspi-shared` `make install` ok; its pytest rerun
  (`p16b_pytest.log`, `run_p16b_py.sh`) was started after fixing a wrong directory in `run_final.sh`.
* 1.28 first build (with `--with-mspi-shared`) linked `libhdf5.so.310` from build-pixi through MSPI-Shared's rpath, so the
  python import failed (`libhdf5.so.310` not found with LD_LIBRARY_PATH replaced). Rebuilt without `--with-mspi-shared`
  (`build.sh` edited): 1.28 has no AirMSPI classes then; the pipeline comparison doesn't need them.
* `script/bug_hunt/py128.sh` now also puts `$CONDA_PREFIX/lib` on LD_LIBRARY_PATH. Use
  `GEOCAL_BUILD_ROOT=/ldata/smyth/geocal-build GEOCAL_128_ENV=... GEOCAL_128_INSTALL=... GEOCAL_128_SRC=/ldata/smyth/geocal-1.28
  BH_BIN=$GEOCAL_128_SRC/python/bin ./py128.sh $PWD/bin_compare.py OUT.json` (first argument is a script path; it runs `python "$@"`).
  Then `bin_compare.py --compare`.

## Brief item 5 result, real 1.28 (maintain_1.28 `8c1797a9f`, python 3.13) against 2.0 at `cf253627c`+ (2026-11-30)
`py128.sh` now also sets `SPICEDATA=$BH_REPO/unit_test_data/spice` (1.28 failed with "latest_leapseconds.tls not found" without it).
`bin_compare.py`, 24 program runs (`/ldata/smyth/geocal-build/bug_hunt/rifle128/bin_128.json`, `bin_20.json`): **20 same, 4 differ**:
* `img_mb` (`shelve_image --multi-band`): **1.28 fails** (`RuntimeError: unregistered class - derived class not registered or
  exported` in `geocal_swig.serialize_write` of a `GdalMultiBand`); 2.0 works. A 1.28 limitation, 2.0 is better.
* `dem_file`, `dem_file_outside`: `GdalDem` heights differ at 1e-8 to 2e-8 m (e.g. 133.0838331671 vs 133.0838331839), so 6e-9
  relative: float noise (different GDAL/Boost/compiler builds), not a behaviour change.
* `igc_to_rpc` (`igc_refraction_gfm.xml`): the fitted RPC differs: printed "Longitude scale" **0.4034 vs 0.405 degrees (0.4 %)**, all
  other printed numbers (8 numeric fields in the summary) agree to the printed digits. **Not explained yet**: could be the
  new fit (GSL to Eigen levenberg-marquardt, 2.0) or refraction handling; worth a closer comparison of the whole RPC (all 90
  coefficients) and its error against the igc over a grid. Not done.
The other programs of F12 item 5 (`sba`, `igc_project`, `dem_generate`, tie points) are not in `bin_compare.py`; not run in 1.28.
1.28 here has no AirMSPI classes (no MSPI-Shared; see above), so the AirMSPI and MSP paths are not compared.
`build-mspi-shared` pytest rerun (`p16b_pytest.log`) was still running at the time of writing (one `F` near the start).

**`igc_to_rpc` difference explained (2026-11-30): an intended change in 2.0, not a regression.** The igc itself agrees: the
ground points of the corners and centre at heights 0 and 2000 m are identical to 1e-9 degree in 1.28 and 2.0
(`/tmp/igc_probe.py`), and offsets and the pixel/height scales agree (1024, 1024, 1000). `Rpc::generate_rpc` differs
(`lib/GeoCalCore/Interface/geocal_rpc.cc`, `git diff maintain_1.28 develop_2_0`): 1.28's fit grid is
`(number_line / Nln) * i` clamped to the last line (integer division, and heights `offset + scale*(ih*2/Nheight - 1)`, which
never reaches Max_height), while 2.0 spans first to last line and sample and Min_height to Max_height inclusive, then
checks the denominators for poles. So the fitted RPC's longitude/latitude scales (extent of the grid) differ: 0.4034/0.8076 (1.28)
against 0.405/0.8119 (2.0), 2.0 covering the full image and height range. Not compared: the RPC's error against the igc on a
fine grid (would show 2.0 is at least as good); not done.

**`build-mspi-shared` pytest rerun with the new plugin (2026-11-30):** 2534 passed, 186 skipped, 39 xfailed, 3 failed
(`p16b_pytest.log`): `misc_test::test_run_tee_failure`, `test_run_tee_file_and_multiline` and
`job_database_check_and_run_test`, the three explained in Step 3 (child `/bin/sh` prints the `libtinfo` message under
`LD_PRELOAD`; they pass in build-pixi). `test_f84_gdal_vicar_write_error` passes, so item B is fixed in both builds.

## `igc_to_rpc` error check and the other pipelines, 1.28 against 2.0 (2026-11-30)
**RPC error (`/tmp/rpc_err.py`, 9801 points: 33 x 33 image points, 9 heights 0 to 2000 m, `igc_refraction_gfm.xml`
OrbitDataImageGroundConnection, `Rpc::generate_rpc(igc, 0, 2000, 20, 20, 20)`, RPC image coordinate against the igc's):**
1.28 rms 2.7e-7 pixel, max 1.3e-6; 2.0 rms 2.4e-7, max 1.4e-6. Both fit to 1e-6 pixel inside the grid, so the 0.4 % scale
difference changes nothing for accuracy there: 2.0 is as good (the grid spans the full image and height range).
**Pipelines** (`script/bug_hunt/pipeline_compare.py`, new: shelve_dem, shelve_igccol, tp_collect --number-x/y 10, sba,
igc_project --write-image, shelve_image, dem_generate, on the Stereo data; results `bug_hunt/rifle128/pipe_128.json`,
`pipe_20.json`; 1.28 with `BH_BIN=<build-1.28>/inst/bin`, since the source `write_image` isn't executable and `igc_project
--write-image` runs it from PATH). All programs exit 0 in both. Results:
* `igc_project` output (40 x 30 image): **identical** (sum 597107, min 265, max 968, std 63.6297).
* `tp_collect`: **96 tie points in 1.28, 98 in 2.0**, with different image points (sum of image 0 lines/samples
  77378/83274 against 80282/85319). Not explained (the collection is the same code in spirit; check with the same tie points
  fed to both).
* `sba`: reduced chi square 2.3784 (1.28) against 2.3848 (2.0), parameters 294 against 300 (the 2 extra tie points);
  consistent, given the different tie points.
* `dem_generate` (60 x 60, 2 images): 2276 good points in 1.28, 2275 in 2.0 (band 1: 3597 against 3596). Heights: mean
  1294.539 against 1294.569 m, and min/max both shifted by 0.031 m: a **systematic 3 cm height offset** between the versions.
  Small, not explained: candidates are the 2.0 pixel convention and RPC handling changes (Phase 11); not traced.
`tiepoint_to_error` and `surface_image_project` not run (need GCP tie points; the bintests make them in process).
