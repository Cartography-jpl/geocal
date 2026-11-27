# Finding problems that come from third party libraries: plan

Written 2026-11-27 (frenchpeas, session a6), at the maintainer's request, after the VRT/VICAR plugin problem
(`vrt_multithread_vicar_plugin_issue.md`) was found by accident in EMIT. Proposed as a step of Phase 10
(`bug_finding_plan.md`), next to F9 (the environment) and F12 (real work on rifle); where it goes in the order is
for the maintainer and the plan's owner. Nothing here has been built or run yet: the sizes, times and thresholds
below are estimates to be measured in step T0.

## 1. Why the VRT problem wasn't found by a test

GDAL 3.10 changed a default (VRT sources read in parallel threads) and the VICAR plugin isn't thread safe. geocal's
tests could not see it, for four separate reasons, and each is a gap of its own:

1. **Only one environment.** The tests run in the current env. Nothing compares a result with what the previous
   env gave, so a changed default or a changed number passes if it is self consistent.
2. **Small, simple data.** One small uncompressed tile. The library's fast paths (threads, block caches, overviews,
   compression, large file offsets) start at sizes and layouts the tests never reach.
3. **Run once, checked loosely.** The failure was random, and when it didn't fail it wrote wrong pixels. A test
   that runs once and checks sizes or a few pixels passes most of the time.
4. **Nobody watches what the libraries do.** A library starting threads, or calling a process wide library (the
   VICAR RTL, CSPICE, HDF5) from them, is invisible to us.

The note `gdal_3_10_to_3_13_review.md` shows the same kinds of change elsewhere (resampling in the output type,
driver choice for `.img`, SRS identification). So the aim is not "test VRTs" but to close the four gaps.

## 2. Rules

* Tests that need data **skip when it isn't there**, the same way the existing ones do (`require_srtm_data`:
  `ELEV_ROOT` set and present; `require_panchromatic_orthobase`; `require_raid`; a C++ test returns if the
  directory is missing). A skip is reported, never a pass.
* Generated data goes in the test's own directory (`test_runs/<suite>/<case>/test_out`, or the pytest tmp
  directory), never in `unit_test_data`.
* Anything that takes more than a few seconds or more than about 100 MB is **not in `make check`**: it is a
  separate target (`make third-party-check`), run at an env update, before a rifle hand off, and before a release.
* A difference between two envs is a finding to explain, not a failure to fix by updating a golden file.
* As for the rest of Phase 10: finding only. A fix in geocal, the plugin or an env file is the plan owner's.

## 3. The data question

Three tiers. The first two need no data from outside, so they run anywhere; the third is rifle's.

### Tier A: generated, small (in `make check`)

Pixel value is a function of line and sample, so the right answer for any window is known exactly and no golden
file is needed. `cart_lab_multifile/create_subset_two_compressed_tiles` (added with the VRT fix) is the model: two
2000 x 2000 Int16 tiles, 8 MB each before compression, made in about a second.

What the generator varies, because each one selects a different code path in a library:

| Dimension | Values |
|---|---|
| Layout | 1 tile, 2 x 1, 2 x 2, 3 x 3 with one tile missing, tiles that overlap, a gap |
| Format and route | VICAR by RTL, VICAR by the GDAL plugin, VICAR memory mapped (VicarLite), GeoTIFF striped and tiled, Erdas `.img`, ENVI, HDF5, NITF, a VRT over each |
| Compression | none, VICAR BASIC and BASIC2, GeoTIFF DEFLATE/LZW/JPEG where exact |
| Type | Byte, Int16, UInt16, Int32, Float32, Float64 |
| Content | the formula (exact), a seeded random field (defeats compression, catches block mix ups), a smooth field plus noise (realistic compression ratios), nodata regions |
| Request | whole image, a window inside one tile, across a join, across four tiles, one pixel, a window on a block edge, decimated and enlarged reads |
| Map | geodetic, UTM, a planet; pixel as area and as point |

The size has to be just past the library's thresholds, not large. The thresholds are read from the library source
in T0 (for GDAL: when the VRT driver uses threads, the block cache size, when overviews are used); 2000 x 2000 was
enough for the VRT case. The full cross product is too many cases for `make check`: there it is a fixed list of
about 30 chosen by pairing the dimensions, and the whole product runs in the separate target.

### Tier B: generated, large (separate target, scratch disk)

The limits that only show with size, generated in a scratch directory (`GEOCAL_LARGE_TEST_DIR`, skipped if unset
or with too little free space) and deleted afterwards:

* a file over 2 GB and one over 4 GB per format that allows it (32 bit offsets and sizes; BigTIFF; VICAR labels);
* an image with more than 2^31 pixels (int overflow in `number_line * number_sample`, in geocal and below it);
* a multifile of several thousand tiles (open file limits, VICAR's fixed unit table, GDAL's dataset pool);
* long runs: the same read 10^4 times watching memory and descriptors (shared with F9 item 5).

Sparse files keep the disk use far below the nominal size where the format allows a hole. Estimate: 10 to 20 GB of
scratch at the peak, tens of minutes. frenchpeas can do this; it doesn't need rifle.

### Tier C: real data (rifle, skipped elsewhere)

Generated data doesn't have what real files have: the SRTM tiles' real labels and the `L2_dem_db.int` index, ocean
tiles that don't exist, the Landsat orthobase's real compression and tile naming, real NITF and HDF-EOS products,
ECOSTRESS and EMIT inputs. For these there is no formula, so the check is one of:

* **two routes** to the same pixels (section 5), which needs no stored answer; or
* **two envs**: digests and statistics from the old env compared with the new one (section 4).

A fixed list of windows, chosen once: SRTM across a tile join, across the date line, at 60 N where coverage ends,
over ocean; the orthobase across a join, at a UTM zone edge; `create_subset_file` of each, aligned and not aligned
with the tiles, with and without `-r average -ot Int16` (the 3.13 resampling change). Data found through
`ELEV_ROOT`, `LANDSAT7_PANCHROMATIC_15M`, `AFIDS_VDEV_DATA` and the paths `require_check.py` already knows.

**Recommendation:** tiers A and B first. They would have caught the VRT problem, they run on both machines and in
any downstream project's CI, and exact truth is better than a digest. Tier C is added for what only real files
have, and is where the ECOSTRESS and EMIT command lines are exercised on their real inputs.

## 4. Old env against new env (the main gate)

An env update is when third party changes arrive, so that is where the check goes.

1. Keep the previous env: before `make update-env`, the lock file and the env directory are kept
   (`build-pixi-prev`, or rebuilt from the previous `pixi.lock` in git).
2. A **characterization suite**, a script that writes one results directory: digests of pixel outputs, and
   numbers as text. Contents: the tier A to C reads and subsets; `create_subset_file` with each resampling; the
   `gdalbuildvrt` + `gdal_translate` command lines ECOSTRESS and EMIT use (from the list in
   `gdal_3_10_to_3_13_review.md`); `map_info`, RPC, GCP and SRS of one file per driver; coordinate conversions
   through OGR/PROJ for a grid of points in each projection we use; SPICE calls (frames, light time, kernels);
   HDF5 and HDF-EOS reads; `gdalinfo` of each output (labels and metadata).
3. Run it in both envs, compare with `script/golden_numeric_diff.py` (numbers as numbers) and exact digests for
   integer images. Each difference is written up: expected (with the changelog entry), or a finding.
4. geocal built at the **same commit** in both, so a difference is the env's.

This also covers silent numeric changes (PROJ grids, a new geoid, Eigen), which nothing else here does.

## 5. Making the tests themselves stricter

* **Two routes.** The same pixels read two independent ways and compared exactly: tiles read directly against the
  VRT and against `create_subset_file`; VicarLite against the plugin against the RTL; GDAL in process against the
  `gdal_translate` command; whole image against tile by tile; geocal's coordinate conversion against PROJ called
  directly.
* **Repeats.** Each case 5 times in a process and compared, in the separate target 50 times. A random failure at
  10 % passes one run nine times in ten.
* **Random cases with a seed.** Random layouts, windows and types from the table in section 3, the seed printed so a
  failure can be rerun (as `pytest-randomly` does for order).
* **Every pixel.** Compare whole arrays, not the size and a corner.

## 6. Watching the libraries

* **Thread watch.** A fixture (C++ `GlobalFixture`, pytest autouse) that counts the threads of the process
  (`/proc/self/task`) before and after each test and reports any the test didn't ask for, with their names. A
  library that starts threads appears the first time a test reaches that path. It is cheap enough for
  `make check`, with an allow list (the ThreadPool, OpenBLAS).
* **Sanitizer builds of the libraries.** `script/tsan_check.sh` and `script/bug_hunt/asan.sh` instrument geocal
  only, so a race inside the plugin is not seen. Build from source with `-fsanitize=thread` and, separately,
  `address,undefined`: the VICAR RTL, vicar-gdalplugin, GDAL, CSPICE, HDF5 and HDF-EOS5, PROJ; into their own
  prefix, used by a geocal sanitizer build. Then run `make check`, the python tests and the characterization suite.
  A week to set up, an afternoon per run after that; at a GDAL or HDF minor version change, not every update.
  Helgrind and DRD need no special build and can be tried first, on the tier A cases only (slow).
* **The inventory.** One table, kept in `claude_notes/`: each library that is process wide and not thread safe
  (VICAR RTL, CSPICE, HDF5 as built, HDF-EOS, PROJ contexts), every way into it (geocal directly, a GDAL driver or
  plugin, python), who holds which lock, and every threading setting we depend on (`VRT_NUM_THREADS`,
  `GDAL_NUM_THREADS`, `OMP_NUM_THREADS`, GTiff `NUM_THREADS`, `GDAL_OF_THREAD_SAFE`). The Phase 8 deny list
  (`geocal_gdal.cc`) is half of it. The rule it should make checkable: no threaded library reaches a process wide
  one except under that library's lock.
* **Build options of the packages.** A script that prints what each package in the env was built with (Blitz
  `BZ_THREADSAFE`, HDF5 thread safety, the GDAL driver and plugin list, PROJ data version) and compares it with
  the previous env. configure already checks the first.

## 7. Changelog review at each env update

What was done for GDAL after the fact, done before adoption: diff `pixi.lock`, list the packages whose version
changed, read the release notes of those geocal calls (GDAL, PROJ, HDF5, HDF-EOS, CSPICE, Boost, Eigen, numpy,
scipy, nanobind, the VICAR packages) for changed defaults, new threading, removed or renamed drivers and options,
changed numerics. The result is a short note per update, like `gdal_3_10_to_3_13_review.md`, and each "worth a
test" item becomes a case in the characterization suite. For GDAL, also diff the list of configuration options
between the two versions' documentation.

## 8. Steps and cost

| Step | What | Where | Estimate |
|---|---|---|---|
| T0 | Read the thresholds from the library sources; measure generation times and sizes; the inventory table | frenchpeas | 2 days |
| T1 | The generator (C++ and python) and the tier A cases, two routes, repeats, every pixel | frenchpeas | 3 days |
| T2 | Thread watch fixture and its allow list | frenchpeas | 1 day |
| T3 | Characterization suite and the two env comparison; first run: GDAL 3.9.2 env against the current one (items 2 to 7 of the GDAL review) | frenchpeas, then rifle | 4 days |
| T4 | Tier B, the separate target | frenchpeas | 2 days |
| T5 | Tier C windows and the ECOSTRESS/EMIT command lines on real inputs | rifle | 3 days |
| T6 | Sanitizer builds of the libraries, one full run | frenchpeas | 5 days |
| T7 | The env update procedure written into `env/` and CLAUDE.md: keep the old env, changelog review, run T3 | either | 1 day |

T1 to T3 give most of the value and would have caught the VRT problem (T1 by wrong pixels, T2 by the threads, T3
as a difference from 3.9.2). T6 is the most work for the least certain return and can wait.

## 9. What this won't find

* A change on a path no case reaches. The table in section 3 is the defence, and it grows with each finding.
* A wrong result that is the same in both envs and both routes.
* Problems in downstream code's own use of the libraries beyond the command lines copied into the suite: ECOSTRESS
  and EMIT need the same gate in their own repositories (the generator and the suite are written so they can
  reuse them).

## 10. Decisions for the maintainer

1. Whether this is a Phase 10 step (after F9, sharing its item 5) or a plan of its own run at env updates.
2. Whether the thread watch goes in `make check` for everyone or only in the separate target.
3. Whether a GDAL 3.9.2 env is worth rebuilding for the first comparison (it settles items 2, 4 and 7 of the GDAL
   review), or whether comparison starts from the current env.
4. Scratch space for tier B on each machine, and whether tier C's window list may be extended with ECOSTRESS and
   EMIT products (which ones are safe to read from the test).
5. `VRT_NUM_THREADS=1` process wide at GDAL registration (open in the GDAL review) is a fix, not a test, but the
   inventory in section 6 is where the case for or against it is made.
