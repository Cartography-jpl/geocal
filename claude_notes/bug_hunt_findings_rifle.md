# Phase 10 on rifle: findings (F12, F14 T5)

The rifle half of Phase 10 (brief: `phase10_rifle_brief.md`). Same columns as `bug_hunt_findings.md` §2, numbered
from 201. Programs in `script/bug_hunt/findings_rifle/`. Scratch results in
`/ldata/smyth/geocal-build/bug_hunt/rifle/`.

## Summary (in progress; updated 2026-11-29 after item 3)

**Numbers.** Step 0 green in both builds. Findings 201 to 206 (six new). Of frenchpeas's earlier findings:
104, 105, 71, 157 confirmed on real data; 107, 109 settled (MSP gives the same result either way); 136 mostly moot
for AFIDS's Int16 Copernicus tiles; 139 partly confirmed; F10.3 explained by 205; K15 and K17 by reading.
**Items run:** 1 (MSP against geocal, Opus), 2 (conform and oracle, build-pixi and the AirMSPI classes in
build-mspi-shared), 3 (ISIS), 5 in part (24 program runs, swig-final against nanobind: no difference; no 1.28 on
rifle). **Not run:** 4 (F4b on a real scene: scene chosen, see its step record), 5 (real pipelines; 1.28), 6 (F14 T5), the
thread sanitizer on the AirMSPI classes, 137/138 (no real MSPI configuration with an extra file found), the
`find_isis_kernel_file` download failure.

**Findings that matter most (all by their programs in `script/bug_hunt/findings_rifle/`):**
* 206: every grid RSM geocal writes says "interpolate linearly" (RSMGGA INTORD = 1) while geocal interpolates
  cubically; MSP honors the field and is 0.16 m (35 x 35 grid) to 0.47 m (15 x 15) off.
* 205: `RsmRationalPolynomial` degree 3 fit of a real image has a denominator zero crossing; written with no check
  (`check_zero_crossing` is called nowhere); MSP rightly refuses it. Explains F10.3.
* 104: geocal can't use its own single section grid once read back from a NITF (confirmed on real data; MSP reads it).
* 71, 157: ISIS subsets are wrong with no error: HiRISE line subset 832 m, LRO NAC 3374 m, CTX sample subset 1105 m;
  and `read_kernel_from_isis` drops the real `pck00009.tpc` kernel of every cube.
* 202: geocal can't read NGA's multi-section grid RSM samples (nonzero grid offset) and fails with a bare
  `AttributeError`. 201: the RSM forward solve stops at 0.1 pixel, not the 0.01 its comment says.
* 204 is not a geocal bug: MSP shifts NITF 2.0 RPCs by half a pixel (MIL-STD-2500A/C show no difference between
  versions).

**What changes frenchpeas's findings:** 107 and 109 have no MSP angle; 136's tiles are Int16; 139's
`l1b1_file_name` is `'fake_name'` (confirmed). Nothing frenchpeas found failed to reproduce on real data.

## Where to resume (keep this current)

Last updated 2026-11-29, Sonnet, after item 2. If this session stops, the next one continues here:
1. **F12.1 done** (2026-11-29). Earlier note: RSMs fitted by geocal: done for the Dallas RPC (findings 205, 206; tool
   `rsm_fit_msp_compare.py`); next trace 205 (diff geocal's TREs against NGA `i_6130a`) and 206 (grid interpolation
   vs STDI-0002). Earlier text: Plan: from a real RPC
   (`/bigdata/smyth/OlderStuff/20090929-Dallas/POI/DallasLove/rpc_row1350_cam03.ntf`, 3744 x 5616), fit with
   geocal as `python/tests/fixtures/rsm_fixture.py` does (`RsmRationalPolynomial(3,3,3,3,3,3,3,3).fit(igc, GeodeticRadianConverter(),
   hmin, hmax, 0, nline, 0, nsamp)`, `RsmGrid(35,35,4)`, `RsmMultiSection(nl, ns, 3, 2, rp)`, `RsmRpPlusGrid`),
   wrap in `Rsm(...)` with `fill_in_ground_domain_vertex`, write a NITF (image segment with `idlvl = 1`, see
   `0203_ms_rewrite.py`), read with `IgcMsp`, compare on the grid of `rpc_msp_compare.py` (corners, last line and
   sample, height range ends). Then check findings 104 (single section grid line range 0..0), 105 (grid TRE with 5+
   fractional digits), 107 (RSMIDA FULLR/FULLC), 109 (height range ends), 110 (section fit), 158 (RPC pole in a
   small image) against MSP. Open: finding 204's cause (MSP's half pixel on one WV2 file).
2. **Items 2 and 3 done** (3: findings 71, 157 confirmed; K15, K17 by reading; `find_isis_kernel_file` with a failed download not run). Item 2 done except the thread sanitizer on the AirMSPI classes (136, 137, 138 need data rifle doesn't have, see the settled table).** **Next: brief items 4 to 6 (5 partly done, see its step record)**: 4 = F4b chain on a real scene (`script/bug_hunt/sba_truth.py`; data: NOT `/data/smyth/...`: that directory doesn't exist on rifle, so `sba_test.py`'s AirMSPI tests skip here. Real tie points are in `/bigdata/smyth/raid21/EcostressForTom/l1b_geo_run_*/tpcol.xml` and `tpcol_sba.xml` (ECOSTRESS runs). No external ground truth exists; the truth is the scene's own parameters: disturb them by known amounts, adjust, check the adjustment returns to them. Refraction on, finding 143); 5 = pipelines 1.28 against 2.0 (`py128.sh` paths need checking on rifle: `GEOCAL_128_ENV`, `GEOCAL_128_INSTALL`, `GEOCAL_128_SRC`, probably `build-swig-final`); 6 = F14 T5 (`script/bug_hunt/env_compare.sh`) (`phase10_rifle_brief.md` §1). Items 2 and later can run on Sonnet.
3. Run any probe with `GEOCAL_BUILD_ROOT=/ldata/smyth/geocal-build script/bug_hunt/py.sh python $PWD/x.py` (and
   `BH_PAM=YES` for NITF RPCs). MSP prints RSMIDA warnings on stdout; filter them with
   `grep -v "^RSMIDA\|^Warning\|^Jtw"`.

## Findings

| # | What | Effect | Input | Reach | Age | How | Step |
|---|---|---|---|---|---|---|---|
| 201 | **`Rsm::ground_coordinate_z` (so `ground_coordinate_approx_height` and `ground_coordinate` of every RSM) stops at 0.1 pixel.** `root(eq, xint, 0.1)` (`rsm.cc:373`) stops when the sum of the absolute line and sample residuals is below 0.1; the comment above says "0.01 pixel accuracy". On NGA's seven RSM sample files MSP reproduces NGA's expected ground points to about 1e-5 m, geocal is off by up to 2.9 cm (about 0.05 pixel), irregularly from point to point. The inverse (`image_coordinate`) agrees with MSP to 1e-6 pixel | W (small) | V | py | old (same line in `swig-final`) | confirmed (`0201`, `rsm_samples_compare.py`) | F12.1 |
| 202 | **NGA's multi-section grid RSM samples (`i_6130d`, `i_6130e`) can't be read, and the error says nothing.** Their RSMGGA has initial x offsets of `-001` per plane, which STDI-0002 allows; `RsmGrid::read_tre_string` refuses any nonzero offset (`rsm_grid.cc:833` to `:842`), pynitf then keeps the TRE as `TreUnknown`, and `geocal_nitf_rsm.py:203` (`i.edition`) raises a bare `AttributeError` with no message. MSP reads `i_6130e` | A, E | V (a real NGA file) | py | old (same check in `swig-final`) | confirmed (`0202`) | F12.1 |
| 204 | **MSP shifts NITF 2.0 RPCs by half a pixel; geocal follows the standards (not a geocal bug; a caution).** It follows the file version exactly: the two WorldView-2 strips that are `NITF02.00` (`10APR30183803-...P001`, `...P002`, `/bigdata/smyth/OlderStuff/CloudDataRaw`) are +0.5 line and +0.5 sample in MSP against geocal (2.09 m on the ground); every `NITF02.10` file agrees to 3e-7 pixel. geocal (through GDAL) reads RPC00B's LINE_OFF/SAMP_OFF as written in both. By reading: STDI-0002 App. E defines `rn = (Row - LINE_OFF)/LINE_SCALE`, and MIL-STD-2500A (NITF 2.0) and MIL-STD-2500C (NITF 2.1) (`MIL-STD-2500A.pdf`, `MIL-STD-2500C.pdf`, untracked in the source tree) both put pixel I(0,0) at the upper left and the image corners at (0,0) to (NROWS-1, NCOLS-1), with no sub-pixel difference between the versions. So the shift is MSP's own convention for 2.0 files. Worth a line in geocal's documentation: results compared with MSP (or a tool built on it) on NITF 2.0 RPC files differ by half a pixel | W (in MSP), cosmetic for geocal | V | py | old | confirmed (`0204_wv2_half_pixel.py`); convention by reading the standards | F12.1 |
| 205 | **`RsmRationalPolynomial::fit` of degree 3 for a real image gives a denominator with a zero crossing, and nothing checks; MSP rightly refuses the result.** From the Dallas RPC (`DallasLove/rpc_row1350_cam03.ntf`, 3744 x 5616, heights -145 to 355 m) geocal fits `RsmRationalPolynomial(3,3,3,3,3,3,3,3)` (the unit test fixtures' choice) and `RsmMultiSection(3, 2, rp)`; MSP refuses both ("Model needs to be a RasterGM model"). Degree 1 and 2 are accepted in geodetic and local rectangular coordinates (`0205_isolate.py`). geocal's own `check_zero_crossing` is True for the degree 3 fit (denominator coefficients other than the constant sum to 2.3 and 2.8) and False for degree 2 (0.2) (`0205_zero.py`); `check_zero_crossing` is called nowhere in `lib/` or `python/` outside its binding and tests. The same family as finding 158 (the RPC fit), and the explanation of F10.3 and the `rsm_ms_rp_np` xfail: geocal writes a model with a pole. The RSMIDA and RSMPCA format is fine (`0205_tre_diff.py`) | W (model with a pole, written with no error) | V | py | old (`check_zero_crossing` unused in `swig-final` too: not checked) | confirmed (`0205_isolate.py`, `0205_zero.py`) | F12.1 |
| 206 | **geocal's grid RSMs tell other readers to interpolate linearly, while geocal interpolates cubically.** `RsmGrid::tre_string` writes RSMGGA's interpolation order as `"1"` (`rsm_grid.cc:692` to `:696`; the comment says "needs to be set to one regardless of what the interpolation type is"), but `RsmGrid` evaluates with Lagrange cubic interpolation (`rsm_grid.cc:213`, `:542`), and `read_tre_string` throws the field away (`:808`). MSP honors the field. On a 35 x 35 x 4 grid fitted to the Dallas RPC, MSP and geocal differ by 0.163 m as written; with that one byte patched to 2 or 3 in a copy of the file they agree to 0.055 m, which is finding 201's forward tolerance (`0206_intord.py`). So every grid RSM geocal writes is evaluated less accurately by MSP, the more so the coarser the grid (0.47 m for 15 x 15); and an RSM from elsewhere with order 1 is evaluated cubically by geocal. The unit test's "MSP agrees to about 0.2 pixel" is this | W | V | py | old (same line in `swig-final`) | confirmed (`0206_intord.py`) | F12.1 |
| 207 | **The real AirMSPI camera model files in the operations area don't load in `MspiCamera`.** `/bigdata/smyth/raid26/MSPI/ANC/AirMSPI/camera/ops/AIRMSPI_CONFIG_CAMERA_MODEL_0005.config` fails with a missing `sample_pitch`, `_0006.config` with a missing `row_numbers` (also the interim 0006 and `_old_format` files). They use the older `origin<row>` lines, with no `X0`, `Y0`, `row_numbers`, and `b<row>` terms without Y0 folded in; nothing in geocal converts them. Converted by hand (`origin<row>` to `row_numbers`/`X0`/`Y0`, Y0 into `b<row>`), 0006 round trips to 0.03 pixel and loads in `AirMspiIgc`/`AirMspiIgcCollection`. Probably a data format change (the chain-test camera was "half converted" in 2024), not a geocal bug: maintainer to decide whether old files must load | E (old data files) | V (real ops files) | py | old (format change predates 2.0: not checked in 1.28) | confirmed (`0240_mspi_camera_real_ops_config.py`) | §16 step 4 |
| 208 | **MSP's order 2 RSMGGA interpolation in y (latitude) is not a 3 node Lagrange window below a cell's midpoint, so MSP and geocal differ for order 2 grids (MSP's behaviour, not geocal's).** On a geocal-written 9 x 9 x 5 grid with `Interpolation_order = 2` (`0216`), MSP's effective weights (`0223`, MSP's line and sample are linear in the node values) are, in x and z, the 3 nodes centred on the nearest node (i-1..i+1 for a fraction below 0.5, i..i+2 above), shifted inside the grid at the edges, as geocal does. In y, for a fraction f below 0.5 they are [0.5f, -2f, 1+1.5f] on nodes i-2, i-1, i (f = 0.2: [0.1, -0.4, 1.3]), which isn't any Lagrange window (it is 1 at f = 0 but extrapolates), and above 0.5 they are i-1..i+1; at the top y cells MSP extrapolates (e.g. [0.375, -1.5, 2.125] on the last three nodes, `0224`) where in x and z it clamps. MSP against geocal: up to 0.095 m and 0.115 pixel between nodes for order 2, 5 mm for orders 1 and 3. The asymmetry between the axes says MSP's y is the odd one out. geocal writes order 3 by default, so it only affects order 2 grids. Settles the brief's "which window" question: geocal's window is MSP's in x and z. **geocal is right, MSP's y is wrong** (`0225_order2_continuity.py`, 2026-12-01): scanning through a cell's midpoint, in x MSP equals geocal to 1e-5 pixel everywhere; in y geocal is continuous at f = 0.5 and MSP jumps by 0.105 line, and above 0.5 MSP uses nodes i-1..i+1 (the window geocal uses below 0.5), so MSP's y window is one node low, and below 0.5 its weights are linear in f, which no quadratic Lagrange window gives. At the nodes both agree exactly | W (in MSP, order 2 only) | V (MSP on a geocal-written grid) | py | new (orders honoured since `24cf26889`) | confirmed (`0216` to `0218`, `0223`, `0224`) | §16 step 2 |
| 209 | **MSP's result for a multi-plane RSMGGA depends on the order of the planes' TREs, and geocal rewrites NGA's `i_6130e` with its planes in the order 003, 001, 002.** geocal reading and rewriting `i_6130e` leaves geocal's own evaluation unchanged (0 m), but MSP on the rewrite differs from MSP on the original by up to 0.31 m (200 points). Permuting the original's RSMGGA TREs alone changes MSP's result by 0.09 to 0.30 m; blanking GGRFEP/GGCFEP or dropping RSMECA changes nothing (0 m). So geocal should write the planes in ascending plane number (and MSP arguably shouldn't care) | W (other readers of geocal-written multi-plane grids) | V (NGA sample) | py | not checked in 1.28 | confirmed (`0222`, last case; scratch `p17r_msp/e_order.py`) | §16 step 2 |
| 210 | **`RsmImageGroundConnection` with no raster has `number_line` and `number_sample` 0, and `Rpc.generate_rpc` from it fails with "linear_least_squares was given a NaN or infinite value".** With NGA's `i_6130a` RSM; with a `MemoryRasterImage` of the right size it works. The error doesn't say why (an empty fit grid); generate_rpc could check for a zero size, or the connection take the size from RSMIDA/the RSM's own image domain | E | V | py | not checked in 1.28 | confirmed (scratch `p17r_msp/d5b.py`) | §16 step 2 |
| 211 | **MSP's GENERIC_RPC reports an image size of offset + scale (4390 x 6030 for the Dallas RPC), not the file's 3744 x 5616; `IgcMsp.number_line`/`number_sample` pass that on.** LINE_OFF 2015 + LINE_SCALE 2375 = 4390, SAMP_OFF 2783 + SAMP_SCALE 3247 = 6030. Pixel (0, 0) is unaffected. MSP's behaviour; a caution for geocal code that takes the size from `IgcMsp` (geocal could take it from the image subheader) | W (small, MSP) | V | py | — | confirmed (scratch `p17r_msp/sz.py`) | §16 step 2 |

## Earlier findings settled on rifle

| # (frenchpeas) | Result on rifle |
|---|---|
| 109 | MSP evaluates geocal-written RSMs (grid, RP degree 2, Dallas RPC) at exactly the bottom and top of the fitted height range at 16 of 16 image points each; geocal's `Rsm.image_coordinate` of those points (read back from the NITF) returns values too. So MSP has no boundary refusal; the geocal refusal of 109 is in its `in_valid_range` test, as frenchpeas described (`0207_104_109.py`) |
| 104 | **Holds on real data, and MSP is right.** geocal's single-section grid fitted to the Dallas RPC, written and read back, has line and sample range 0..0; `RsmImageGroundConnection.image_coordinate` fails at 9 of 9 interior points (`RuntimeError`), while MSP reads the same TRE and evaluates it everywhere (`0208_104_igc.py`). So geocal's reader is wrong, not the TRE |
| 105 | **Holds on real data.** A 15 x 15 x 4 grid fitted to the Dallas RPC (3744 lines) written with 7 fractional digits (11 character fields) is refused by MSP ("Model needs to be a RasterGM model"), where the same grid with 2 digits is read; geocal writes the overflowed TRE with no error (`0209_105_grid_digits.py`). Side results: with 12 character fields a 35 x 35 x 4 grid is over the 99,999 byte TRE limit, and geocal says so clearly; and the 2 digit 15 x 15 grid differs from MSP by 0.47 m (the 35 x 35 grid by 0.16 m), so the geocal/MSP grid difference grows with the grid spacing, which points at the interpolation (finding 206) |
| 107 | **No effect in MSP.** MSP gives the same ground points (to 1e-6 m, inside, at the last line and sample, and outside the image) with FULLR/FULLC patched to 100, and with MAXR/MAXC patched to 100, in a copy of an accepted geocal RSM (`0210_107_fullr.py`); it warns that these fields are "out of range" even for NGA's own files. So 107 matters only to readers that use the domain (geocal itself). Also seen: geocal writes MAXR/MAXC as 3744/5616 for a 3744 x 5616 image, i.e. a count, the same slip as FULLR |
| 110, 158 | Not checked with MSP: both are about geocal's fitting (sections, RPC generation), which MSP doesn't do; frenchpeas's numbers stand. 205 is the RSM sibling of 158 (a fitted denominator with a zero crossing) |
| 139 | **Partly confirmed by running it** (`build-mspi-shared`, `0212_139_airmspi.py`, `0212_139_band.py`): `AirMspiIgc.l1b1_file_name` returns `'fake_name'` while the time table's file is `unit_test_data/mspi/3.l1b1.hdf5`. `AirMspiIgc.band = b` moves the ground point (bands 0 to 6: latitude 34.5466 to 34.5694) but `pixel_time(2, 600)` is the same for every band (`19:12:12.418004`) and `number_line` stays 8, as 139 says of the time table. Not run: `set_gimbal` and the AirMspiOrbit gimbal. Observation, not a finding: `band = 8, 9, 10` are accepted (the camera has more bands than the L1B1 file has rows for), `band = 7` raises "Row number not assigned to row index: 33", 100 and 1000 raise out of range (`0213_airmspi_band_range.py`) |
| 136 | **Mostly moot for AFIDS's data.** The Copernicus tiles are `Int16` in all 24 sampled of 26,476 (`/bigdata/tllogan30/copernicusDEM/copdem_v1_L2_tif/*_cop_v1_L2.tif`, 3601 x 3601; the sibling `fab3601` tiles are Int16 too), so the integer read truncates nothing for them. The finding stands for a Float32 source (the Copernicus original) and for `RasterMultifile`'s missing `read_double` override |
| 137, 138 | Not settled: no real MSPI configuration file with `extra_initial_camera_model` found on rifle (searched `/data/smyth/MSPI-Ground`, `MSPI-Shared`, `unit_test_data/mspi`); frenchpeas's numbers (`f170`, `f171`, from the test configuration) stand. Needs a real AirMSPI config set from the MSPI team |
| 71 | **Confirmed on real cubes** (`0214_071_subset.py`, `/bigdata/smyth/IsisTestCubes`): `isis_to_igc(cube, subset=[3000, 0, 200, ncol])`, pixel (i, j) against the full image's (3000 + i, j): HiRISE (`hirise.cub`, 60000 x 2048) **0.26 s and 832 m** off; LRO NAC (`lnac.cub`, 51200 x 2532) **2.07 s and 3374 m** off. A sample subset: HiRISE raises ("The image has 400 samples, but the context camera has 2048"), LRO NAC runs silently and is 3382 m off, i.e. the samples are ignored as 71 says. So the HiRISE sample subset is refused with a message, the NAC one is silently wrong |
| 157 | **Two parts confirmed on real cubes.** (a) CTX (`ctx.cub`, 52224 x 5000, `0214_071_subset.py`): a line subset is exact (1e-4 m) but a sample subset `[3000, 200, 200, 400]` is **1105 m** off with no error, the sample sibling of 71. (b) `read_kernel_from_isis` (`0215_157_kernels.py`): on every saved cube (LRO NAC, WAC and the rest) `TargetAttitudeShape` is a list whose first entry is a real kernel (`$base/kernels/pck/pck00009.tpc`), not "Table", and the code drops it (`t[1:]`, `isis_support.py:52`); the other list keys (`TargetPosition`, `InstrumentPointing`, `InstrumentPosition`) do start with "Table", so the intent works for them. So the planetary constants kernel is missing from the kernel list of every such cube. Not run: `find_isis_kernel_file` with a failed download (`curl -sL` without `-f`; by reading) |
| K15 (candidate 15) | **Narrow, by reading** (not run): `TiePointCollectPicmtch` projects the second surface image onto the first's map (`_proj_img(image_index2, mi of image 1)`, `tie_point_collect_picmtch.py:336`), so for the generated surface images both have one map and `img1.ground_coordinate(sic2)` (`:409`) is right. It is wrong only when the caller passes two pre-made `surface_image_fname` entries on different maps (the code can't tell). The `surface_image_fname[0]` / `[1]` tests (`:316`) use fixed positions instead of `image_index1` / `image_index2`, so with image indexes other than 0 and 1 a surface image is regenerated or skipped for the wrong image (not run) |
| K17 (candidate 17) | **By reading, not run** (`spiceinit web=true` needs the ISIS web service, not reachable from rifle's firewall): `LroPdsToIsis` always runs `spiceinit ... web=true` after converting (`isis_support.py:288` to `:296`), so an offline conversion fails with `CalledProcessError` and no hint that the web is needed. The symlinks (`os.symlink(f"{t}.vis.even.cub", isis_fname)`, `:388`) have a relative target, which POSIX resolves against the link's directory: dangling if `isis_fname` is not in the directory of the PDS file |
| F10.3 (MSP refuses a multi-section RSM geocal writes) | **Not geocal's TRE format.** NGA's own multi-section rational polynomial samples (`i_6130c`, `i_6130g`), read by geocal and written back with geocal, are read by MSP and agree with the originals to 5e-9 m (`0203`). The refusal comes from the fitted model having a denominator zero crossing (finding 205), which MSP checks and geocal doesn't. (MSP refuses NGA's own `i_6130d` with the same message; not traced.) |
| 186 (`msp_model_list`) | **Confirmed on rifle, and worse: a crash, not an error.** `Msp.msp_model_list("NoSuchPlugin")` dies with SIGSEGV (exit 139): `lib/Msp/msp.cc:177` uses `findPlugin`'s result with no null check (the `IgcMsp` constructor at `msp.cc:26` checks it). Fix: the same check (`0219_msp_model_list_unknown.py`, 2026-12-01) |

## Step records

### Step 0: rebuild (2026-11-29, about 1.5 h, mostly build time)
* `build-pixi`: `make check` 222 passed, 0 failed; `installcheck` 2227 passed, 210 skipped, 3 xfailed.
* `build-mspi-shared`: `check_all.sh --clean`, every step ok (warnings: 33, 0 new); Python tests with its preload
  2248 passed, 3 failed (the known `LD_PRELOAD` ones: `run_tee*` x2, `job_database_check_and_run`), 186 skipped.
* `airmspi_dem --run-long`: passed (10 min 37 s), the first full run of it.

### F12.1 part 1: NGA's RSM sample set (2026-11-29)
* `/bigdata/smyth/SampleRsm`: NGA's RSM test files `i_6130a`..`g` with NGA's expected values per case (the `.xls`
  converted to CSV in `bug_hunt/rifle/samplersm` with a throwaway env). New tool `script/bug_hunt/rsm_samples_compare.py`:
  forward (`ground_coordinate_approx_height`) and inverse (`image_coordinate`) for geocal, MSP and the spreadsheet,
  compared pairwise. The spreadsheets have known errors (maintainer), so they are only a third vote.
* Cases 1, 2, 6, 7 (rational polynomial, and multi-section RP for 3 and 7): geocal and MSP agree to 1e-6 pixel inverse
  and to 3 cm forward (finding 201). Case 3 too, except two inverse rows whose spreadsheet ground points are
  nonsense (2e32 pixel in both).
* Spreadsheet errors found (both implementations agree against them): a copied latitude (case 1, r 6144 c 5120 h 500);
  rows with lat/lon in other units (the height 0 diagonal of cases 1 to 3, 6 and 7, skipped); inverse expected
  values 0.1 to 0.7 pixel from both implementations (all cases; both agree to 1e-9, so most likely a convention
  or rounding in the spreadsheet), and several gross ones (77, 500, 1362, 3830 pixels).
* Cases 4, 5 (multi-section grids): finding 202.
* MSP prints "RSMIDA fullr/fullc/minr/maxr/minc/maxc number is out of range" for NGA's own files, so that warning
  is not by itself evidence against a geocal file.

### F12.1 part 2: real RPC files against MSP (2026-11-29)
* New tool `script/bug_hunt/rpc_msp_compare.py` (`BH_PAM=YES`): grid with corners and last line/sample, heights at
  the bottom, middle and top of each RPC's height range. 8 files: 4 WorldView-2 strips, 3 Dallas, `rpc.ntf`.
* 7 agree to 3e-7 pixel inverse and 5 cm forward (the 5 cm is the forward solve tolerance, as in 201). One WV2 file
  is half a pixel off: finding 204.

### F12 item 2, part 1: conform_drv and oracle_drv in build-pixi (2026-11-29, Sonnet; about 10 minutes of run time)
* `factory_index.py`: 358 classes, 297 with a factory object, 61 with none (frenchpeas had 69 with none; 8 more
  built here from the JPL data). The 61 are mostly abstract bases; concrete ones: `AirMspiTimeTable`,
  `CartLabMultifile`, `DemTiledFile`, `DemMapInfo`, `RasterMultifile`, `RasterImageTiledFile`, `IbisColumn_*`,
  `DidDatum`, `ThreadPool`. Full list `bug_hunt/rifle/no_object.txt`.
* `conform_drv.py`: 316 classes, none crashed or timed out. `oracle_drv.py`: 358 classes, none UNFINISHED.
  Reports: `bug_hunt/rifle/conform_report.txt`, `oracle_report.txt`.
* **Nothing new in the conformance failures.** Every class with a failed check is already named in
  `bug_hunt_findings.md` (ArgusCamera, CameraRadialDistortion, DatumGeoid96, Geodetic, IgcArray,
  IgcRollingShutter, IpiImageGroundConnection, OrbitDataImageGroundConnection, OrbitScCoorOffset, OrbitTimeShift
  and the rest of the list). I did not re-triage each check against its finding; the failing check names and
  magnitudes in the report match the accepted list's kinds (finite difference tolerances, geocentric latitude).
* **Oracles: 86 classes with differences, 38 not named in `bug_hunt_findings.md`.** Most are the informational
  "mutators: change_to_geodetic360" line. Real differences in the unnamed ones, all small:
  * `Landsat7Global`: `number_file_read` is 0 after one read and 2 after `read_all` twice (a counter, not data).
  * `NoCoverage` (and likely every `GeoCalException` subclass): the unpickled copy's `source_file`, `source_function`
    and `source_line` point into libstdc++ (`std::_Construct`) or nanobind, not into the place the exception was
    raised. Cosmetic: the traceback of a copied exception is wrong.
  * `AirMspiNavData`, `LocationToFile`, `PlanetConstant`: can't be pickled. Not new: frenchpeas's sweep found no class
    1.28 pickled that 2.0 doesn't (finding 117 is the only one), so 1.28 didn't pickle these either.
  * `ArrayAd_double_1` (golden archive and table): the `cols` read is a different garbage number each time
    (1633906533, 21983, 22034, 301990400): an uninitialized member of an empty `ArrayAd`. Probably frenchpeas's
    "uninitialized" family; not matched to a number.
  * `AveragedImageGroundConnection`: setting a DEM changes `footprint_geometry` and `gsd_values` in the 8th digit
    (`/p:dem/.h` 100.1 vs 100.0 between two orders of the same `set dem`): the order of the two `set dem` calls
    matters; the same as finding 31's family (a DEM set on a wrapper).
* Not done in part 1: the AirMSPI classes (need build-mspi-shared), and the ten JPL-data classes by name.

### F12 item 2, part 2: AirMSPI classes in build-mspi-shared (2026-11-29)
* New wrapper `script/bug_hunt/py_mspi.sh` (py.sh with build-mspi-shared's `PYTHONPATH` and `LD_PRELOAD`, results in
  `geocal-build/bug_hunt_mspi`). `factory_index.py` there: 358 classes, 298 with an object (the AirMSPI roots build).
* `conform_drv.py` and `oracle_drv.py` over the 15 AirMSPI classes (`AirMspi*`, `GroundMspi*`, `Mspi*`,
  `ObserverMspiGimbal`): no crash, no timeout. Conformance: all 437 failed checks are the accepted MSPI paraxial
  forward/backward difference of 2 to 3 pixels (`conform_accepted.tsv`); nothing else failed.
* Oracles: `AirMspiNavData` and `ObserverMspiGimbal` can't be pickled (same as the other classes in part 1);
  `MspiCamera.ypr` set then read back gives different angles but the same rotation (the third angle is exactly
  pi/2, gimbal lock; look vector changes by 9e-16, `0211_mspicamera_ypr.py`): not a bug.
* Finding 139 partly confirmed (table above). Not yet run: 137, 138 (MSPI configurations), 136 (AFIDS Copernicus
  tile type), and the thread sanitizer on the AirMSPI classes.

### F12 item 3: ISIS (2026-11-29)
* Saved cubes in `/bigdata/smyth/IsisTestCubes` (ctx, hirise, lnac, rnac, lnac2, wac) work; `isis_to_igc` of the
  full cubes takes about 2 s each.
* Finding 71 confirmed (HiRISE 0.26 s / 832 m, LRO NAC 2.07 s / 3374 m with a 3000 line start). Finding 157 (a) and
  (b) confirmed (table above). New tool: `findings_rifle/0214_071_subset.py`, `0215_157_kernels.py`.
* K15 and K17 by reading (table above). Not done: `find_isis_kernel_file` with a failed download (needs the web
  or a mocked `curl`), the other F8.3 questions.

### F12 item 5: pipelines, last SWIG state against nanobind (2026-11-29, Sonnet) -- partial
* **There is no 1.28 install on rifle** (`geocal-build-1.28` doesn't exist here; frenchpeas's 11,000 comparisons used
  it). What is here is `build-swig-final` (the tag `swig-final`, 2.0 with SWIG, python 3.14), so this compares the
  last SWIG build against the nanobind build, which tests the Phase 6 switch, not the 1.28 to 2.0 changes. New
  wrapper `script/bug_hunt/py_swigfinal.sh` (results in `geocal-build/bug_hunt_swigfinal`, programs from
  `swig-final-src/python/bin`).
* `bin_compare.py` (24 small runs of the programs: `shelve_image`, `shelve_dem`, `write_image`, `gdal_to_erdas`,
  `nitfinfo`, `gdal_to_nitf`, `shelve_igccol`, `igc_to_rpc`, with the files they make read back and summarized):
  **24 commands, 0 differ** between the swig-final and nanobind builds (outputs in `bug_hunt/rifle/bin_sf.json`,
  `bin_20.json`).
* Python test totals, SWIG baseline (`phase5_baseline`) against now: `build-mspi-shared` 2532 tests, 3 failed, 270
  skipped, now 2440 tests, 3 failed (the same preload ones), 189 skipped: 92 fewer tests (SWIG-only tests removed
  in Phases 5 and 6) and 81 fewer skips (tests that now run); no new failure. `build-pixi`: baseline 2532 tests,
  0 failed, 285 skipped; now 2227 passed, 210 skipped, 3 xfailed, 0 failed.
* **Not done:** the real pipelines of the brief (`sba`, `igc_project`, `dem_generate`, RSM generation, tie point
  collection, the AirMSPI and ISIS paths) with real inputs under both builds and the outputs compared: needs real
  inputs chosen and run (hours of run time); a real 1.28 comparison needs `maintain_1.28` built here
  (`git branch maintain_1.28` exists; build with its own env).

### F12 item 6 (F14 T5): the data paths settled; the rest not started (2026-11-29)
* **Test data on rifle** (neither `EMIT_TEST_DATA` nor `ECOSTRESS_TEST_DATA` is set in the environment):
  * EMIT: `/ldata/smyth/emit-test-data/latest` (43 MB shown by `du`; `README`, `ang20220224t195402_*` raw, gps, pps and
    `rdn` files) -- the path `dir_fixture.py` already knows. `/beegfs/store/shared/emit-test-data/latest` doesn't
    exist here. `/home/smyth/Local/emit-test-data` is a link to `/arcdata/smyth/emit-test-data`.
  * ECOSTRESS: `/ldata/smyth/ecostress-test-data/latest` (L1A, L1B RAD and GEO `.h5` files, the RunConfig `.xml`
    files); `/home/smyth/Local/ecostress-test-data` is a link to `/arcdata/smyth/ecostress-test-data`, the same
    files. So tier C can look for `ECOSTRESS_TEST_DATA`, then `/ldata/smyth/ecostress-test-data/latest`, then
    `/home/smyth/Local/ecostress-test-data/latest`, then skip.
* `env_compare.sh OLD NEW` needs two build directories with their own pixi env and geocal installed at the same
  commit. Rifle has `build-pixi`, `build-newest` and `build-newpkgs`, each with a `pixi.toml` and `pixi.lock`; which
  of them is the previous env (the lock before the last update, in git history of `env/`) was not checked. Not run:
  the tier C windows, the ECOSTRESS and EMIT command lines on real inputs, the two env comparison.

### F12 item 4: scene chosen, not run (2026-11-29)
* No SBA ground truth exists as data. The AirMSPI SBA data the unit tests name (`/data/smyth/...`) is not on rifle
  (so `sba_test.py`'s AirMSPI tests skip here), and `/bigdata/smyth/raid21/EcostressForTom` is old (maintainer).
* **Scene (maintainer's suggestion):** `/home/smyth/Local/ecostress-build/build-pixi/end_to_end_test_l1b_geo`, a
  finished ECOSTRESS L1B_GEO end to end run of orbit 03663 (2019-02-27): `ECOv003_L1B_ATT_*.h5`,
  `ECOv003_L1B_GEO_*.h5` (778 MB), reference images `ref_1_pass_2.img`, `ref_1_pass_3.img`, initial projections
  `proj_initial_1_pass_{2,3}.img`, the matched tie points `tpmatch_1_pass_{2,3}_0/tpcol.ibis`, final projections
  `proj_final_1_*.img`. It has no `igccol` or shelved tie point file: the strategy code that made it is
  `ecostress/l1b_geo_process.py`, `l1b_geo_strategy.py`, `l1b_geo_strategy_3pass.py` (`/ldata/smyth/ecostress-level1`,
  branch `geocal_2.0`), so the igc collection has to be rebuilt from the ATT file, the orbit and the camera.
* **Caveat:** this is one image matched to a reference image (GCP tie points), so the adjustment is a one image
  orbit and camera correction, not a multi-image bundle adjustment. It is still the real chain (collect tie points,
  adjust). The truth is the scene's own corrected parameters: disturb them by known amounts, adjust, and check the
  result returns to them. Refraction on (finding 143: the residual leaves it out) needs an igc with a refraction.
* Method to follow: `script/bug_hunt/sba_truth.py`'s `exact`, `noise` and `collect` parts, with the real igc and
  `tpcol.ibis` points in place of the synthetic ones. Not started; best done in a session that can read the
  ECOSTRESS strategy code in full.
