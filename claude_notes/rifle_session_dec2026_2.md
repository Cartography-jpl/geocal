# Rifle session, second December session (fix plan 2 §16)

Started 2026-12-01 at `d3080e15a` (branch `rifle_dec2`), Opus with Sonnet subagents. Brief:
`rifle_brief_dec2026_2.md`. Logs in `<build>/p17r_*.log`. Update after each step.

## WHERE TO RESUME
Env updated from the lock (below). Steps 0 to 5 done (Sonnet subagents ran 2 to 5 in parallel). New findings 207 to 211 in `bug_hunt_findings_rifle.md`,
186 confirmed as a segfault. **Session finished (2026-12-01): nothing left to run on rifle.** Branch `rifle_dec2` is
ready for frenchpeas to fetch and merge. The fixes below (186, 207 docs, 208 comment, 209, 210, 211) are for frenchpeas.
Maintainer's decisions (2026-12-01), for frenchpeas to carry out:
* **186: fix** (null check of `findPlugin` in `msp_model_list`, `msp.cc:177`, as the constructor does at `:26`).
* **207: document only** (`MspiCamera` reads the current format; the old `origin<row>` ops configs don't load).
* **208: no change in geocal.** Checked that geocal isn't the one wrong (`0225_order2_continuity.py`): in x geocal equals
  MSP; in y geocal is continuous across the cell midpoint and MSP jumps 0.1 line, with a window one node low. MSP's y is
  wrong; small, and only for order 2 grids. Maybe a line in `RsmGrid`'s comment (the "to be checked on rifle" one at
  `rsm_grid.cc:183` can now say what MSP does). STDI-0002 App. U's wording on the window was not found on rifle either.
* **209: fix**: write the RSMGGA planes in ascending plane order.
* **210: option b**: `RsmImageGroundConnection` takes its size from the RSM when no raster is given.
* **211: option b**: `IgcMsp` takes `number_line`/`number_sample` from the NITF image subheader, not CSM's image size.
* **No reports outside JPL** (NGA's damaged `i_6130d`, MSP's 208, 209, 211). (Also: `i_6130d.zip` on rifle is damaged
  too, "missing 3 bytes", so there is no clean copy here.)
* **The untraced 1.28/2.0 differences** (`tp_collect` 96/98 tie points, `dem_generate` 3 cm): **accepted**, not traced.
* **`-Wshadow` in `orbit_array_test.cc:177`** (from `d56ab2ddd`): **done on rifle** (maintainer approved): the local
  `t0` in `orbit_array/no_points` renamed `t_empty`, clang-formatted; build-mspi-shared rebuilt with no warnings
  (`p17r_wshadow.log`), `orbit_array` suite passes.

## Steps
0. [x] Env: build-pixi updated from the committed lock
1. [x] build-pixi: configure, all, check 225/225, install ok, installcheck 0 failures
2. [x] MSP rechecks (as expected; findings 208 to 211, 186 a crash)
3. [x] ISIS (all as expected)
4. [x] build-mspi-shared (all pass; 1 new warning, finding 207)
5. [x] Real-scene checks (as far as geocal classes allow; no findings)
6. [x] If time is left: nothing to run (all three done in the first session, see below)

## Env (step 0)
The pull was already done (HEAD `d3080e15a`, after `bbd8ee480`). The plugin (`hb0f4dca_3`) and expat (2.11.0) matched,
but **the env did not match the lock otherwise**: `pixi.toml` had the channel's `spice` where the lock has conda-forge
`cspice` (`aa00b359c`), and the afids packages were older builds (afids `hac6b8dd_2` against `hb0f4dca_6`, vicar `_2`
against `_4`, libblitz `_1002` against `_1003`, pynitf `_2` against `_3`, ...; gettext, openblas, libtirpc and xorg-libxpm
dropped). Updated with `make -C env update-env` (`env/Makefile.local` on rifle gives the rifle paths, MSP and ISIS;
log `build-pixi/p17r_update_env.log`, exit 0). Backups: `build-pixi/pixi.{toml,lock}.before_p17r`. Now `pixi.toml` differs
from the committed one only in the `configure =` line. SPICE is now the shared `libcspice` (headers in `include/cspice`),
so build-pixi is reconfigured (same arguments) before the build. build-mspi-shared uses build-pixi's env (no own
`pixi.toml`), so it gets the same env and needs the same reconfigure.
The env update procedure (gotcha 11) for this lock was done on frenchpeas at `aa00b359c`
(`env_update_2026_11_28_cspice.md`); rifle's step 1 tests are the check here.

## Step 1: build-pixi (`run_p17r.sh`, logs `p17r_configure.log` ... `p17r_installcheck.log`)
Reconfigured (same arguments; SPICE now `-lcspice` from the env), `make all`, `geocal_test_all`, `make check`: **225 of
225 pass** (`copernicus_dem` included). `make install` ok. `make installcheck`: **2599 passed, 211 skipped, 5 xfailed,
0 failed** (`test_f84` included). frenchpeas: 2525 passed, 288 skipped, 2 xfailed.

## Step 5: real-scene checks (logs and scripts `build-pixi/p17r_scene/`; `run2.sh <script>` runs it in 2.0 and 1.28)
Only geocal classes on real data: ECOSTRESS's and EMIT's python aren't ported to 2.0, so no pipeline reruns (the
ECOSTRESS products used were made by a 1.x pipeline). 2.0 is compared with real 1.28 (`build-1.28`). **No new findings;
every difference follows an intended fix.**
* **P2 (53, land/water mask):** orbit 06415 grid (`ecostress-level1/python/end_to_end_run/l1b_geo_06415/ref_1_pass_1*.img`),
  mask `SrtmLwmData("/raid25/SRTM_2014_update/srtm_v3_lwm")` subset as `l1b_proj.py` does (`p2_lwm.py`, `p2_*.log`).
  `read_all_double() > 0.5`: 4,370,144 land pixels in 2.0, 4,249,394 in 1.28; the 120,750 that differ (of 48.1 M) are all
  land in 2.0, water in 1.28, only 23 within 2 px of the edge. 1.28 gives only 0/1 (truncated), so mixed coastal pixels were
  water; 2.0 has 238,936 fractional pixels. The intended D6 fix. (`read_all()` still truncates, as documented.)
* **P4 (60, 90):** `MapReprojectedImage` onto the same grid: corner (0,0) 141 in the ref, 0 in 1.28, 141 in 2.0; row 0 and
  column 0 keep all nonzero data in 2.0 (1223/1250 of 1223/1250; 1.28: 223/214). Interior max error 1 (141.99999999999758
  truncated by the integer read, both versions). `GeometricModelImage` (identity, 2000 x 2000 crop): 2.0 exact, 1.28 537
  pixels wrong (last column). `CcorrMatcher`, 200 real points at whole and half pixels: whole pixel 118 succeed in 1.28,
  121 in 2.0 (3 more: 90's last offset); of the 118 common, 103 identical, 4 within 1 px, 11 more than 1 px (some 2.0
  results at the search window edge; not traced beyond 60 and 90). Half pixel: 2.0 returns x.5, 1.28 whole pixels (90).
  EMIT's obs/camera matching not run (EMIT python).
* **P5 (47/59):** Ceres (`/bigdata/smyth/DawnGpuWork/SPC170222/`, naif 2000001; the unit test's `/data/smyth/...` path doesn't
  exist on rifle, so it skips there), 15 points (`p5_ceres.py`): identical in 2.0 and 1.28 to 9 digits. Expected: the input is
  Planetocentric, whose latitude was already right; 59 only matters for a geodetic latitude, which no Ceres class has. A
  no-regression check only. EMIT `SubCamera` fit not run (EMIT python).
* **P6:** not run (`EmitIgcCollection`, EMIT python).
* **P10:** MAIA and OCO-3 deferred (maintainer decision). `MemoryMultiBand` (32) on a real 3 band VRT
  (`ecostress-build/build-pixi/end_to_end_test_l1b_geo/map_scaled.vrt`, `p10_mmb.py`): 2.0 reads a band after the parent is
  gone and writes are shared between handles; **1.28 segfaults** on that read. The fix works on real data. One-record
  `PosCsephb`: no real CSEPHB file found on rifle; not checked.

## Step 3: ISIS (build-pixi; logs `build-pixi/p17r_isis/`). All as expected, no new findings.
* **71 (`0214_071_subset.py`, `071_*.log`)**: time difference 0 to 1.2e-7 s; ground difference HiRISE 0 m (line and
  line+sample; the line+sample subset no longer raises), LRO NAC 0.19 mm (was 3374/3382 m), CTX 0.2 mm (line+sample was 1105 m).
* **157, `read_kernel_from_isis` one-liner (`157.log`)**: True for the LRO cubes (`lnac`, `lnac2`, `rnac`, the `wac*` cubes);
  **False for `ctx.cub` and `hirise.cub`, and that is right**: their `TargetAttitudeShape` is the single value
  `$mro/kernels/pck/pck00008.tpc` (no pck00009; a scalar was never dropped). The brief's "every line True" doesn't hold
  for the Mars cubes.
* **157, full-image ground points** (`0230_157_ground_points.py`, new and old (first list entry dropped) behaviour in
  separate processes, 9 points per cube at -3000 m; `157gp_*.log`): hirise, ctx: same kernel list, 0 m; lnac, wac:
  `pck00009.tpc` now loaded, points bit-identical (0 s, 0 m). No real cube lists `mars_iau2000`, so the override is only
  covered by `bug_hunt_p15_test.py`'s label fixture.
* **pytest `--run-manual`** (`pytest.log`): 21 passed, 13 skipped (they need `--run-long`). With `--run-long` too
  (`pytest_long.log`, 30 min): `isis_to_igc_test.py` + `isis_support_test.py` 11 passed, 3 skipped (skips written into the
  tests: spiceinit fails on that dataset, needs /raid28 data, and one more).

## Step 4: build-mspi-shared (logs `build-mspi-shared/p17r_*.log`, scratch `p17r_mspi/`)
No real AirMSPI L1B1 or flight navigation files on rifle, only the chain-test data: the real-data bullets use those plus
the real camera configs (`/bigdata/smyth/raid26/MSPI/ANC/AirMSPI/camera/ops/`).
* Reconfigured (same arguments; `SPICE_CFLAGS` now `include/cspice`). `script/check_all.sh -j 20 --clean`
  (`p17r_check_all.log`): build ok, **check 225 of 225**, **golden ok**, ecostress-archive 9 ok, format, engine and binding
  names, binding sweeps, lint ok. **Exit 1 for one new warning**, not MSPI: `orbit_array_test.cc:177`, `Array<double, 1> t0(0)`
  in `orbit_array/no_points` shadows the fixture's `t0` (`-Wshadow`), added by `d56ab2ddd` (P13, today). Not fixed here
  (a one-word rename on frenchpeas, e.g. `t_empty`).
* `make install` ok. pytest with the preload (`p17r_pytest.log`): 2619 passed, 187 skipped, 5 xfailed, 4 failed: the 3
  explained ones (libtinfo under `LD_PRELOAD`) and `isis_support_test::test_find_isis_kernel`, also the preload: the child
  `curl` dies (`undefined symbol BrotliDefaultAllocFunc`, exit 127). It passes in build-pixi. Expected for this build.
* **124**: the `notify_change` bindings compile for `AirMspiIgc` and `GroundMspiIgc`; changing the camera, then the gimbal
  parameters changes a live `IgcMapProjected`, which then matches a new one exactly (max diff 0) both times (`f124.py`).
* **Real camera models**: the ops `_0005`/`_0006` configs don't load in `MspiCamera` (**finding 207**: old format). Converted
  by hand (`master0006.config`), `AirMspiIgc` and `AirMspiIgcCollection` load with the chain-test nav and L1B1 and round trip
  (0.002 line); gimbal 1.25, 0, 0.059 as in the file; the collection's 2 images share the gimbal. `MspiGimbal` loads the real
  configs and the `camera_update` gimbal xml; the `AIRMSPI_CAMERA_*.xml` camera updates don't load ("class version
  St6vector...", probably an old archive format; not pursued).
* **132**: `AirMspiOrbit` on the chain-test `3.nav_gimbal.hdf4` (34611 rows) and the test hdf: the last intervals work,
  `orbit_data(max_time - 1e-6)` works, exactly `max_time` raises (half open, intended) (`f132.py`).
* **139** (`p17r_0212_139_*.log`, `p17r_0213_*.log`): `l1b1_file_name` is the real path; band 7 raises "Row number not
  assigned to row index: 33"; -1, 100, 1000 raise "Out of range"; bands 0 to 6, 8, 9, 10 accepted, each a different ground
  point. The file has one L1B1 row, so a band change can't show a change of `number_line`/time table/Ipi time range (not
  checkable here, as the brief said).
* **138** (`f138.py`): no real `extra_initial_camera_model` on rifle; with a synthetic extra (Y0, `camera_yaw`),
  `MspiCamera(base, extra)` and the merged one-file camera agree to 8.5e-7 degree (14 bands, 5 samples); the extra moves
  the result by 0.20 degree, so the check is real.
* **137** `ground_mspi_orbit`, **ThreadErrors** `air_mspi_orbit` and `mspi_gimbal`: pass. **154**: the `parameter_mask`
  setter compiles.
* Notes: `py_mspi.sh` imports sometimes fail once with `undefined symbol PyErr_SetRaisedException` and work on a retry (not
  investigated); `py_mspi.sh` needs `GEOCAL_BUILD_ROOT` and an absolute script path.

## Step 2: MSP rechecks (logs `build-pixi/p17r_msp/`; reproducers `findings_rifle/0216` to `0224`)
* **Fit compare, Dallas RPC** (`fit.log`), geocal against MSP forward / inverse: rp3 and rp2 3.97 mm / 3.1e-7 px, **grid
  4.49 mm / 0.0063 px (was 0.158 m / 0.249 px)**, ms_rp3 and ms_rp2 3.53 mm / 3.2e-7, rp_grid 4.37 mm / 0.0035. **rp3 and
  ms_rp3 now fit** (refused at `cf253627c`) and MSP agrees to 4 mm. As expected.
* **`0206_intord.py`** (`intord.log`): INTORD now written 3. Patched to 1, 2, 3: MSP against geocal 0.166 m, 4.6 mm, 2.6 mm
  (order 1 differing is expected: geocal honours the patched value only on read).
* **`rsm_samples_compare.py`**, all cases (`samples.log`): cases 1-3, 5-7 forward 1.4 to 5.2 mm, inverse up to 7.3e-7 px, case
  5 3.1e-4 px (was 6.7e-4). Case 4 still the damaged file (clear error; MSP refuses too). So the ragged-plane edge checks
  (grid edges, plane edges, outside) couldn't be done on NGA data; edges were checked on a geocal grid (next item).
* **Order 2 window** (`0216`-`0218`, `0223`, `0224`; `order2*.log`, `yweights.log`, `edgew.log`): in x and z MSP uses the 3 nodes
  centred on the nearest node and shifts inside the grid at edges, as geocal. **In y it doesn't (finding 208)**: below
  fraction 0.5 weights [0.5f, -2f, 1+1.5f] on i-2..i, and it extrapolates at the top cells. Order 2: up to 0.095 m / 0.115 px
  against geocal; orders 1 and 3: 5 mm.
* **`rpc_msp_compare.py`** (`rpc.log`): forward 4.29 mm, inverse 3.1e-7 px, no failures (unchanged).
* **D5 on real data** (`0221`, `d5.log`): no refusals. `check_zero_crossing` False for NGA a, b, c, e, f, g and MSP's own fit;
  `generate_rpc` with the 1 px default passes on the Dallas RPC; with each NGA RSM as source, `generate_rpc`,
  `RsmRationalPolynomial` degree 3 and 2 and `RsmGrid.fit` pass. (`generate_rpc` needs a raster attached: finding 210.)
* **MSP reading geocal-written RSMs** (`0222`, `readsgc.log`, 147 points each): rp2 with and without FULLR 3.97 mm / 3.1e-7 px;
  rp degree 1 4.6 mm; rp 3/1 4.0 mm; ms degree 1 19.7 mm / 0.036 px (a poor fit, not MSP); grid 30x30x4 incl. 20 px outside
  5.6 mm / 0.0068 px. Not tested: no ground domain (geocal refuses to write the TRE, so nothing for MSP), and trimmed planes
  or x/y offsets in a geocal-written RSMGGA (the fit gave no NaN nodes). **`i_6130e` rewritten by geocal: MSP differs from MSP
  on the original by up to 0.31 m (finding 209: plane TRE order).**
* **RPC/IGEOLO convention vote** (`0220`, `conv.log`): **MSP puts RPC (0, 0) at the pixel centre**, as geocal and GDAL (not
  afids `rpcfwd`): at (0, 0), the last pixel and the middle MSP equals geocal's RPC to 0.1-0.3 mm (a 0.5 px shift would be
  0.4 m, GSD 0.58 m). `IgcMsp`/`msp.cc` pass line and sample to CSM unchanged. **IGEOLO: no vote**: MSP ignores it for an RPC
  NITF (overwritten, 0.0 m change); not tested on an RSM NITF.
* **186** (`0219`): `msp_model_list("NoSuchPlugin")` segfaults (null `findPlugin` result, `msp.cc:177`). Recorded in the
  settled table.
* Also: MSP's GENERIC_RPC image size is offset + scale (finding 211). The "fullr number is out of range" messages are MSP's
  own RSMIDA warnings (finding 107).
* The env's `geocal` module was intermittently missing during the run (the concurrent `make installcheck`, editable
  install); runs were retried; all numbers are from complete runs.

## Step 6
The brief's three items were finished late in the first session (`rifle_session_dec2026.md`): item 3 `env_compare.sh`
like for like ("Step 7 result", only VICAR plugin differences), item 4 1.28 against 2.0 pipelines ("Brief item 5 result"
and the pipeline section), item 5 AirMSPI under TSan ("Item 5 result", clean). Not rerun. Still open from there: the
`tp_collect` 96/98 tie point and `dem_generate` 3 cm differences between 1.28 and 2.0 (not traced).
