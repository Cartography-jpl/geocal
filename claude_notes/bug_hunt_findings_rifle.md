# Phase 10 on rifle: findings (F12, F14 T5)

The rifle half of Phase 10 (brief: `phase10_rifle_brief.md`). Same columns as `bug_hunt_findings.md` §2, numbered
from 201. Programs in `script/bug_hunt/findings_rifle/`. Scratch results in
`/ldata/smyth/geocal-build/bug_hunt/rifle/`.

## Summary (in progress)

* Step 0 (rebuild) done. Item 1 (MSP against geocal) in progress: NGA's RSM sample set and 8 real RPC files done;
  still to do: geocal-fitted and written RSMs over a grid with the corners and height ends, and findings 104, 105,
  107, 109, 110, 158 against MSP.
* Not yet run: items 2 to 6.

## Where to resume (keep this current)

Last updated 2026-11-29 after the `0205_isolate.py` commit. If this session stops, the next one continues here:
1. **F12.1, still to do:** RSMs fitted by geocal: done for the Dallas RPC (findings 205, 206; tool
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
2. Then brief items 2 to 6 (`phase10_rifle_brief.md` §1). Items 2 and later can run on Sonnet.
3. Run any probe with `GEOCAL_BUILD_ROOT=/ldata/smyth/geocal-build script/bug_hunt/py.sh python $PWD/x.py` (and
   `BH_PAM=YES` for NITF RPCs). MSP prints RSMIDA warnings on stdout; filter them with
   `grep -v "^RSMIDA\|^Warning\|^Jtw"`.

## Findings

| # | What | Effect | Input | Reach | Age | How | Step |
|---|---|---|---|---|---|---|---|
| 201 | **`Rsm::ground_coordinate_z` (so `ground_coordinate_approx_height` and `ground_coordinate` of every RSM) stops at 0.1 pixel.** `root(eq, xint, 0.1)` (`rsm.cc:373`) stops when the sum of the absolute line and sample residuals is below 0.1; the comment above says "0.01 pixel accuracy". On NGA's seven RSM sample files MSP reproduces NGA's expected ground points to about 1e-5 m, geocal is off by up to 2.9 cm (about 0.05 pixel), irregularly from point to point. The inverse (`image_coordinate`) agrees with MSP to 1e-6 pixel | W (small) | V | py | old (same line in `swig-final`) | confirmed (`0201`, `rsm_samples_compare.py`) | F12.1 |
| 202 | **NGA's multi-section grid RSM samples (`i_6130d`, `i_6130e`) can't be read, and the error says nothing.** Their RSMGGA has initial x offsets of `-001` per plane, which STDI-0002 allows; `RsmGrid::read_tre_string` refuses any nonzero offset (`rsm_grid.cc:833` to `:842`), pynitf then keeps the TRE as `TreUnknown`, and `geocal_nitf_rsm.py:203` (`i.edition`) raises a bare `AttributeError` with no message. MSP reads `i_6130e` | A, E | V (a real NGA file) | py | old (same check in `swig-final`) | confirmed (`0202`) | F12.1 |
| 204 | **MSP and geocal differ by exactly half a pixel on one of two similar WorldView-2 files (open: which is right).** `10APR30183803-M1BS-052356630010_01_P001.NTF` and `10AUG01064635-M1BS-052382654060_01_P001.NTF` (`/bigdata/smyth/OlderStuff/CloudDataRaw`) have the same TREs (PIAIMC, RPC00B, STDIDC, USE00A) and IMD version 22.2. geocal reads RPC00B's LINE_OFF/SAMP_OFF as written in both. MSP's `image_coordinate` is +0.5 line and +0.5 sample from geocal's for the first file (2.09 m on the ground) and equal (1e-7 pixel) for the second. All other real RPC files checked agree to 3e-7 pixel (3 Dallas `rpc_*.ntf`, the other two WV2 strips, `unit_test_data/rpc.ntf`). Most likely MSP applies a pixel-center convention from some other header field of the first file; not yet traced | W (one of the two) | V | py | not checked | confirmed (`0204`, `rpc_msp_compare.py`) | F12.1 |
| 205 | **MSP refuses the rational polynomial and multi-section RSMs geocal fits for a real image** ("Model needs to be a RasterGM model", "Sensor model creation failed for all images in file"). From the Dallas RPC (`DallasLove/rpc_row1350_cam03.ntf`, 3744 x 5616, heights -145 to 355 m) geocal fits `RsmRationalPolynomial(3,...)` and `RsmMultiSection(3, 2, rp)` the way the unit test fixtures do, writes them, and MSP can't make a model from either; the grid and RP plus grid RSMs fitted the same way are read. The same refusal as F10.3 and as NGA's own `i_6130d`. The unit tests pass only because their small test RPC happens to be accepted. Narrowed (`0205_tre_diff.py`): the grid and RP plus grid files MSP accepts carry the same geocal RSMIDA as the refused RP file, so **the refusal is in RSMPCA**, not RSMIDA. RSMPCA compared with NGA's `i_6130a` (`0205_tre_diff.py RSMPCA`): NGA uses a rectangular ground domain and degree 1/1/1 polynomials; geocal a geodetic (radian) domain, x and y scales of 3.5e-4 and 1.9e-4 rad, degree 3/3/3. **Isolated (`0205_isolate.py`): it is the degree, not the coordinate system.** Degree 1 and 2 fits are accepted (geodetic: 2e-4 m from geocal; local rectangular: 0.018 m); degree 3 is refused in both geodetic and local rectangular coordinates. So MSP rejects geocal's degree 3/3/3 numerator and denominator for this image, most likely because the fitted cubic denominator is close to zero somewhere in MSP's checked domain (the kind of finding 158) or MSP limits the denominator's order. Next: and check the fitted denominator for a zero inside the domain (finding 158's kind; `Rsm` has `check_zero_crossing`) | E or W (one of the two) | V | py | not checked | confirmed (`rsm_fit_msp_compare.py`) | F12.1 |
| 206 | **geocal's grid RSMs tell other readers to interpolate linearly, while geocal interpolates cubically.** `RsmGrid::tre_string` writes RSMGGA's interpolation order as `"1"` (`rsm_grid.cc:692` to `:696`; the comment says "needs to be set to one regardless of what the interpolation type is"), but `RsmGrid` evaluates with Lagrange cubic interpolation (`rsm_grid.cc:213`, `:542`), and `read_tre_string` throws the field away (`:808`). MSP honors the field. On a 35 x 35 x 4 grid fitted to the Dallas RPC, MSP and geocal differ by 0.163 m as written; with that one byte patched to 2 or 3 in a copy of the file they agree to 0.055 m, which is finding 201's forward tolerance (`0206_intord.py`). So every grid RSM geocal writes is evaluated less accurately by MSP, the more so the coarser the grid (0.47 m for 15 x 15); and an RSM from elsewhere with order 1 is evaluated cubically by geocal. The unit test's "MSP agrees to about 0.2 pixel" is this | W | V | py | old (same line in `swig-final`) | confirmed (`0206_intord.py`) | F12.1 |

## Earlier findings settled on rifle

| # (frenchpeas) | Result on rifle |
|---|---|
| 109 | MSP evaluates geocal-written RSMs (grid, RP degree 2, Dallas RPC) at exactly the bottom and top of the fitted height range at 16 of 16 image points each; geocal's `Rsm.image_coordinate` of those points (read back from the NITF) returns values too. So MSP has no boundary refusal; the geocal refusal of 109 is in its `in_valid_range` test, as frenchpeas described (`0207_104_109.py`) |
| 104 | **Holds on real data, and MSP is right.** geocal's single-section grid fitted to the Dallas RPC, written and read back, has line and sample range 0..0; `RsmImageGroundConnection.image_coordinate` fails at 9 of 9 interior points (`RuntimeError`), while MSP reads the same TRE and evaluates it everywhere (`0208_104_igc.py`). So geocal's reader is wrong, not the TRE |
| 105 | **Holds on real data.** A 15 x 15 x 4 grid fitted to the Dallas RPC (3744 lines) written with 7 fractional digits (11 character fields) is refused by MSP ("Model needs to be a RasterGM model"), where the same grid with 2 digits is read; geocal writes the overflowed TRE with no error (`0209_105_grid_digits.py`). Side results: with 12 character fields a 35 x 35 x 4 grid is over the 99,999 byte TRE limit, and geocal says so clearly; and the 2 digit 15 x 15 grid differs from MSP by 0.47 m (the 35 x 35 grid by 0.16 m), so the geocal/MSP grid difference grows with the grid spacing, which points at the interpolation (finding 206) |
| F10.3 (MSP refuses a multi-section RSM geocal writes) | **Not geocal's TRE format.** NGA's own multi-section rational polynomial samples (`i_6130c`, `i_6130g`), read by geocal and written back with geocal, are read by MSP and agree with the originals to 5e-9 m (`0203`). MSP gives the same refusal ("Model needs to be a RasterGM model") for NGA's own multi-section grid sample `i_6130d`, so the refusal is in what MSP accepts, not in how geocal writes. Which property of `rsm_ms_rp_np` triggers it is still open |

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
