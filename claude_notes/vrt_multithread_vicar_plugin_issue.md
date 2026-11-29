# EMIT l1b_geo failure: GDAL multithreaded VRT reads vs. the VICAR GDAL plugin

Written 2026-11-26 as a handoff note. It covers the investigation, the fix
made in geocal, and open follow-up work for another session.

## Symptom

An EMIT run (`/home/smyth/Local/EmitHawaiiTest/o2625503`, run as
`l1b_geo_process ./run ../../emit-test-data/latest/l1_osp_dir l1b_geo_run_config.json`
inside the pixi env `/home/smyth/Local/emit-build/build-pixi`) failed in
`L1bProj.proj_scene` -> `L1bOspDir.write_ortho_base_subset` ->
`CartLabMultifile::create_subset_file` with:

```
RuntimeError: CartLabMultifile::create_subset_file failed system command.
  Command: gdal_translate -ot Int16 /tmp/35ac-c864-a073-eca7 /tmp/35ac-c864-a073-eca7_2
```

The log of the failing run is `o2625503/run/l1b_geo.log`. Only scene 7
(`ref_initial_007.img`) failed.

## Environment

- GDAL 3.13.3 (conda-forge), from the pixi env above.
- VICAR GDAL plugin: conda package `vicar-gdalplugin-1.13`, built from
  `Cartography-jpl/vicar-gdalplugin` rev `0846161e3`. A local checkout at the
  same rev is in `/home/smyth/Local/vicar-gdalplugin`. The plugin is
  `$CONDA_PREFIX/lib/gdalplugins/gdal_vicar.so`. It registers as driver
  `VICAR` ("VICAR dataset (.img), JPL Version") and replaces GDAL's built-in
  VICAR driver. It is built on the VICAR RTL (`vicar-rtl`, local checkout
  `/home/smyth/Local/vicar-rtl`).
- geocal: this checkout (rev `e6577fe0a`), the same rev as the conda package
  `geocal-20261021`.
- The last well tested GDAL version for EMIT is **GDAL 3.9.2**.

## Root cause

`create_subset_file` runs `gdalbuildvrt` to mosaic the Landsat7Global tiles
(5x5 degree, BASIC-compressed VICAR files under
`/arcdata/backup/raid22/band4_VICAR`). It runs a second `gdalbuildvrt` to
subset, then `gdal_translate` (or, with no `Translate_arg`, an in-process
`gdal_create_copy` from the VRT).

Newer GDAL (I believe from 3.10, but check the NEWS file) reads the sources of
a VRT in parallel threads when the sources don't overlap. The default is
`VRT_NUM_THREADS=ALL_CPUS`. The VICAR plugin, and the VICAR RTL under it, is
not thread safe. The RTL keeps global state: unit tables, label/compression
buffers and so on. When two VICAR sources are read at once, the outcome is
random:

- `ERROR 4: '.../s40e145_band4' not recognized as being in a supported file format`
  (gdal_translate exits with 1). This is the error seen in the EMIT run.
- A segmentation fault (exit 139).
- An occasional success.
- Probably also silently corrupted pixel data in some cases. This was not
  proven, but it is plausible with a race of this kind.

### Why only scene 7

The problem can only happen when the subset needs **more than one** tile file.
With a single source there is no parallel read. In this run, scenes 1, 2, 7 and
8 each cross a tile boundary, and both tiles exist on disk. Scenes 1, 2 and 8
got lucky: scene 1 only reaches about 0.01 degree into its second tile, and 2
and 8 are lopsided. Scene 7 (lat -40.60 to -39.40, lon 148.3 to 150.0)
straddles the -40 degree line between `s40e145_band4` and `s45e145_band4`
almost evenly. Both threads therefore spend a long time decompressing at the
same time, so it nearly always collides. Any multi-tile scene can fail on a
given run. The `ref_initial_*.img` files for multi-tile scenes from runs with
the unfixed geocal should be treated as suspect.

### Reproduction (standalone, no EMIT needed)

Run this inside the pixi env (`cd /home/smyth/Local/emit-build/build-pixi && pixi run bash`):

```
D=/arcdata/backup/raid22/band4_VICAR
gdalbuildvrt -q a.vrt $D/s40e145_band4 $D/s45e145_band4
gdalbuildvrt -q -te 148.315171504 -40.5990765172 149.974802111 -39.3980211082 \
   -tr 0.000527704485488 0.000527704485488 -r average b.vrt a.vrt
gdal_translate -q -ot Int16 b.vrt out                          # fails most of the time
gdal_translate -q -ot Int16 --config VRT_NUM_THREADS 1 b.vrt out  # always works
```

Observed results: the default settings failed in 6 of 7 runs (a mix of
"not recognized" errors and segfaults). With `VRT_NUM_THREADS=1` all runs
succeeded, and all outputs had the same `gdalinfo -checksum` (48310).

The same thing through geocal:

```python
import geocal
obase = geocal.Landsat7Global("/arcdata/backup/raid22", 3)
mi = geocal.read_shelve("/home/smyth/Local/EmitHawaiiTest/o2625503/run/map_info_initial_007.xml")
obase.create_subset_file("ref.img", "VICAR", [], mi, "-ot Int16", "", 0, True)
```

## Fix made in geocal (staged, not committed)

The change is in `lib/CartLab/cart_lab_multifile.cc`, `CartLabMultifile::create_subset_file`:

- `gdal_translate` is now run as `gdal_translate --config VRT_NUM_THREADS 1 ...`.
- The no-`Translate_arg` branch, which reads the VRT in-process, now wraps the
  read in `CPLConfigOptionSetter("VRT_NUM_THREADS", "1", false)`. This option
  is thread-local and restored when it goes out of scope. `<cpl_conv.h>` was
  added to the includes.
- A comment explains why.

The two `gdalbuildvrt` calls only read metadata, so they don't need the
option.

### Build and install that was done

The build is out-of-tree in `/home/smyth/Local/geocal-20261021-build`. It was
configured inside the pixi env with the same options as the conda recipe
(`/home/smyth/Local/afids-conda-package/geocal/recipe.yaml`):

```
/home/smyth/Local/geocal-20261021/configure --prefix="$CONDA_PREFIX" \
  --with-spice=/home/smyth/Local/afids-conda-package/afids-conda-channel/bld/rattler-build_geocal_1792606537/work/cspice \
  --without-mspi-shared --without-afids --disable-static --without-documentation
make -j 30 all && make install && rm -f $CONDA_PREFIX/lib/libgeocal.la
```

After that, `extra_for_setup` was prepended to `setup_geocal.sh` and
`setup_geocal.csh`, as the recipe does. The result was checked to be identical
to the packaged versions. Before installing, every file of the original geocal
package was backed up to
`/home/smyth/Local/geocal-20261021-build/orig-pkg-backup/geocal-orig.tgz`,
with the paths relative to `$CONDA_PREFIX`.

To restore the original package, run
`tar xzf geocal-orig.tgz -C $CONDA_PREFIX`, or reinstall the package with pixi.

Verification so far:

- The standalone geocal reproduction above succeeded 6 of 6 times, with
  identical pixel checksums.
- A full rerun was made into `o2625503/run2`, with output in `o2625503/run2.out`.
  It **finished successfully**: `Done with l1b_geo processing`, exit status 0,
  no ERROR/CRITICAL in `run2/l1b_geo.log`, and LOC/OBS/GLT written for all 10
  scenes. Tiepointing and SBA ran. Scenes 1, 7, 8, 9 and 10 ended up with no
  tiepoints: 1 and 7 got QA "Good", while 8, 9 and 10 got QA "Suspect". These
  are mostly-ocean scenes (Bass Strait, around Hawaii), so this is probably
  expected and not related to this bug, but it wasn't investigated.
- `make -j 20 check` (C++ unit tests) passed against the new build.
  `make installcheck` (Python tests) was **not** run.

## ECOSTRESS (GDAL 3.11.5) is affected too

I checked the ECOSTRESS env at `/home/smyth/Local/ecostress-build/build-pixi`.
It has GDAL 3.11.5, geocal-20260627 and vicar-gdalplugin 1.13. Its
`libgeocal` has no `VRT_NUM_THREADS` handling.

- **Same code path.** `python/ecostress/l1b_proj.py` calls
  `Landsat7Global.create_subset_file(..., "VICAR", [], mi, "-ot Int16")` for
  every scene, and also calls it for the land/water mask
  (`SrtmLwmData`, `/raid25/SRTM_2014_update/srtm_v3_lwm`). The diagnostic
  `l1b_geo_generate_tiff.py` calls it as well.
- **Same failure under GDAL 3.11.5.** The two-tile reproduction above gave,
  over 4 default runs: a segfault; `s45e145_band4 not recognized`; an abort
  with `malloc(): invalid size (unsorted)`, which is heap corruption; and one
  exit-0 run. With `VRT_NUM_THREADS=1` both runs worked.
- **Silent corruption is confirmed.** The exit-0 default run had pixel
  checksum 58897, but the correct value (all single-threaded runs, in both
  the 3.11 and 3.13 envs) is 48310. So a "successful" run can produce a wrong
  reference image with no error. That would feed bad data into image
  matching instead of crashing.
- **CORRECTION (see "ECOSTRESS V8.03 impact" below):** an earlier version of
  this note said ECOSTRESS was probably hit harder than EMIT. That was wrong
  for the production configuration. The test above used EMIT's band 4 setup
  (2x averaging). ECOSTRESS production matches against Landsat band 62 at
  native resolution, and GDAL never takes the threaded path for that read.
- **The LWM tiles did not reproduce the problem.** A 3x3 block of LWM tiles
  gave the correct checksum in 4 of 4 default runs. Those tiles are
  `COMPRESS='NONE'`, while the Landsat tiles are `COMPRESS='BASIC'`. This
  suggests the unsafe state is in the BASIC decompression path of the RTL or
  plugin, which is a useful lead for the plugin fix. Four runs don't prove
  that uncompressed reads are safe, though.
- **Fix for ECOSTRESS.** Use a geocal with commit `1c76384b6`, or plugin
  1.14. `VRT_NUM_THREADS=1` works as a stopgap. With the production band 62
  configuration, none of these are needed for correctness (see "ECOSTRESS
  V8.03 impact"). They only matter if a 30 m or 15 m Landsat band is used.

## vicar-gdalplugin 1.14 (plugin fix), tested 2026-11-26

vicar-gdalplugin 1.14 (`vicar-gdalplugin-1.14-hac6b8dd_0`, built from
`485828aaa`, which carries commit `d271dac51` "Serialize calls into the VICAR
RTL with a process wide mutex") adds a process-wide recursive mutex around all
VICAR RTL calls. It also sets `GDAL_DCAP_RASTER`.

The EMIT env was updated with `pixi update vicar-gdalplugin && pixi install`
in `/home/smyth/Local/emit-build/build-pixi`. pixi also bumped expat/libexpat
from 2.9.0 to 2.11.0, and nothing else changed. The locally built geocal (with
the `VRT_NUM_THREADS` fix) was left in place. The previous lock file is saved
as `geocal-20261021-build/orig-pkg-backup/emit-build-pixi.lock.before-vicar-gdalplugin-1.14`.

Results (GDAL 3.13.3, `VRT_NUM_THREADS` unset, so GDAL's default threaded
VRT reads were in use):

- The two-tile `gdal_translate` reproduction gave 10 of 10 runs with exit 0
  and the correct checksum 48310. With 1.13 almost every run failed.
- An in-process Python stress test, `/tmp/emit_dbg/v114/stress.py`, used a
  4-tile mosaic and read a 4000x4000 window around the point where the four
  tiles meet. It compared GDAL threaded reads (5 times), and then 8 Python
  threads reading at once, against a single-threaded reference. There were 0
  mismatches and 0 errors. As a control, the same script in the ECOSTRESS env
  (plugin 1.13) **segfaulted**, so the test does detect the bug.
- The `Assuming DCAP_RASTER` debug warning is gone.
- geocal `make check` passes.
- The full EMIT rerun (`o2625503/run3`) finished with exit 0 and no errors.
  All 10 `ref_initial_*.img` match run2 by pixel checksum, and all 30
  LOC/OBS/GLT files are byte-identical to run2.

Note that, with the patched geocal, `create_subset_file` forces
`VRT_NUM_THREADS=1`, so the EMIT pipeline run is a regression check of the new
plugin, not a test of its threading. The threading fix is shown by the raw
GDAL and Python tests above.

The original failed run also turned out better than feared. Its
`ref_initial_*.img` for the other multi-tile scenes (1, 2, 8) have the same
pixel checksums as run2 and run3, so those were not corrupted. That is luck
only, because silent corruption was shown to happen (see the ECOSTRESS
section).

## When GDAL actually reads VRT sources in parallel (from GDAL 3.11.5 source)

The GDAL 3.11.5 source is in `/home/smyth/Local/gdal-src` (only `frmts/vrt`
was extracted). The threaded mosaic path is in
`VRTSourcedRasterBand::IRasterIO` and `VRTDataset::IRasterIO`, which call
`CanMultiThreadRasterIO`. It is used only when all of these hold:

- the request is at least 1,000,000 pixels (`MINIMUM_PIXEL_COUNT_FOR_THREADED_IO`);
- all sources are simple sources;
- at least 2 sources contribute to the request window;
- the contributing sources' destination windows don't overlap, allowing
  0.1 pixel of slack;
- the sources are distinct datasets;
- `VRT_NUM_THREADS`, falling back to `GDAL_NUM_THREADS` and then `ALL_CPUS`,
  allows more than 1 thread.

In `create_subset_file`, the large requests reach the inner mosaic VRT only
when the outer subset VRT **downsamples** (`-tr` coarser than the tiles, with
`-r average`). At the same resolution with a fractional source offset, the
reads go through 128x128 blocks, each under 1 Mpixel, so they stay single
threaded.

This was checked with a gdb breakpoint on `GDALGetGlobalThreadPool`, on a
band 62 two-tile north-south mosaic:

| Read | Breakpoint hit? |
|---|---|
| native resolution | no |
| 2x average | yes (and it segfaulted) |
| band 4 at 2x (EMIT case) | yes |

The thread count observed in `/proc` agreed. Tiles that overlap by one
column, as the band 62 east-west neighbours do, also disable the threaded
path.

Consequences:

- **EMIT** is exposed because it subsets band 3/4 30 m tiles at 60 m (2x).
- **ECOSTRESS** subsets at `round(60 / ortho resolution)`. Bands 1-5 and 7
  (30 m) give scale 2 and are exposed; band 8 (15 m) gives scale 4 and is
  exposed. Bands 61 and 62 (58.4 m) give scale 1: the `-tr` equals the tile
  resolution, so they are **not** exposed.

## ECOSTRESS V8.03_rc3 impact assessment (2026-11-27)

The code is the `V8.03_rc3` tag in `/home/smyth/Local/ecostress-level1`. Its
locked env (`env/linux/pixi.lock`) has GDAL 3.11.5, geocal-20260627 and
vicar-gdalplugin 1.13. The OSP is `ecostress-test-data` tag `V8.03_rc3`.

**Code paths through GDAL VRTs:**

1. **`L1bProj.resample_data` -> `Landsat7Global.create_subset_file`**
   (L1B_GEO, tiepointing passes 2 and 3 of `L1bGeoStrategy3Pass`; the
   production strategy is the copy in the OSP's `l1b_geo_strategy_config.py`).
   This is the only exposed path. The landsat band is 62 for day and night in
   every OSP tag from V6.00 to V8.03_rc3, so it runs at native resolution and
   is **not exposed in production**. Verified through geocal with a band 62
   production-style subset: 3 of 3 runs used 1 thread and gave an identical
   checksum.

   Under band 5 (scale 2), the same call silently produced 3 different
   checksums in 3 runs, with no error.

   It would become exposed if someone runs with `--landsat-band` set to
   1-5, 7 or 8, or changes `landsat_day_band`/`landsat_night_band` in the OSP.
2. **The LWM `create_subset_file`** is only called with `include_mask=True`.
   `L1bTpCollect` calls `proj()` without it, so it is not used in production.
3. **`L1bGeoGenerateTiff`** uses `create_subset_file`, but `generate_tiff = False`
   in the OSP, so it is not used in production.
4. **Browse and KMZ** (`l1b_geo_generate_kmz.py`, `l1cg_generate.py`
   `write_browse`, `l1ct_generate.py` `write_browse`) build
   `gdalbuildvrt -separate` VRTs over the uncompressed VICAR files written by
   `geocal.mmap_file`. Each band has a single source, so the threaded path is
   never taken. The empirical check agreed: PNG 6 of 6 and KMZ 3 of 3 were
   identical to the `VRT_NUM_THREADS=1` output.

   `l2ct_generate.py` uses GTiff/JPEG inputs.
   `l1b_geo_generate_map.py` is disabled (`generate_map_product = False`).

**What would happen if the exposed path were hit** (any non-band-6 Landsat
band):

- **Crash or "not recognized" in `gdal_translate`.** This is a subprocess, so
  `create_subset_file` raises RuntimeError. `L1bTpCollect` builds `L1bProj`
  with `pass_through_error=True`. Despite the name, in `resample_data` that
  means "log a warning and swallow the exception". The scene is skipped for
  that pass, and `qa_file.encountered_exception` is set. The PGE does not
  fail.
- **Silent corruption.** In the band 4 example, whole runs of rows (about 10%
  of the image) were replaced by real Landsat texture from the wrong place.
  Row 50 best matched line 1388 of the same tile when it should come from line
  16769, about 3.8 degrees away. That real-looking texture even appeared over
  ocean, where the correct data is zero.

  The corrupted reference goes into picmtch. The likely result is fewer
  matches, which can push the scene below the 75-tiepoint
  `min_tp_per_scene`, so its tiepoints are dropped. There is a smaller risk
  that false tiepoints survive RANSAC (threshold 3) and bias the Huber-loss
  SBA.
- **Effect on final products.** When a scene loses its tiepoints, it gets no
  pass 3 attitude breakpoint, and its correction is interpolated from
  neighbours or pass 2. Its `GeolocationAccuracyQA` drops from Best to Good,
  Suspect or Poor, and the tiepoint count and CE68 metadata change. Any
  geolocation error then flows into the L1B_GEO lat/lon/height/view geometry,
  the L1B_ATT corrected attitude, the L1B_GEO KMZ, the L1CG/L1CT gridded and
  tiled radiance and their browse, and L2T (from L1CG), plus the external L2
  products that use L1B_GEO.

## Open question: make vicar-gdalplugin thread safe instead?

The geocal change is a targeted workaround for one code path. A better
long-term fix is in the plugin, because the real defect is a GDAL driver that
isn't safe to use in the threaded ways current GDAL takes for granted. The
same failure could come up anywhere VICAR files are read through GDAL with
threads, for example:

- other VRT mosaics, including ones built by users or by EMIT/ECOSTRESS
  scripts, or made with `gdalwarp -multi`/`-wo NUM_THREADS`;
- Python code using threads;
- GDAL's own worker threads in newer algorithms.

Options, roughly from cheapest to most work:

1. **A global mutex in the plugin.** Serialize every call into the VICAR RTL
   (Open/Identify, IReadBlock, IWriteBlock, label reads and writes, Close and
   FlushCache) behind one process-wide recursive mutex, using `std::recursive_mutex`
   or GDAL's `CPLMutex`/`CPLMutexHolder`. This is probably the realistic fix. It
   gives correctness with little code, and costs only parallelism, which we
   don't need. The decompression is cheap compared to everything else, and EMIT
   already parallelizes across processes. Check that "Identify"/"Open" paths
   are covered too: the "not recognized" error suggests Open itself failed
   because of corrupted shared state.
2. **Advertise non-thread-safety to GDAL**, if GDAL has a mechanism for this.
   Look at `GDAL_OF_THREAD_SAFE` (in `gdal.h`, 3.10 and later), the
   `GDALThreadSafeDataset` work and any driver metadata item that VRT
   multithreading checks. Find out whether VRT decides on multithreading per
   source driver, or only by source type and overlap. If there is a hook, the
   plugin should use it, but that is not enough by itself (see the other
   threaded callers above).
3. **Make the VICAR RTL itself thread safe.** This is a large job (global unit
   tables, static buffers, the Fortran heritage) and is likely not worth it.
4. **Use GDAL's built-in VICAR driver** for reading, at least for the Landsat
   orthobase. Check whether it reads BASIC/BASIC2 compressed files correctly
   and fast enough, and why the JPL plugin replaces it. There may be label or
   geotiff-property handling that geocal depends on. This only makes sense if
   the plugin isn't needed for those uses.

Even with a fixed plugin, it is probably worth keeping the geocal workaround
as defense in depth. It is cheap and only affects that one function.

Small plugin issue seen while debugging: with `CPL_DEBUG=ON` GDAL prints
`Assuming DCAP_RASTER for driver VICAR. Please fix it.` The plugin should set
`GDAL_DCAP_RASTER`.

## Follow-up: other problems from the newer GDAL (3.9.2 -> 3.13.x)

We don't know of any other breakage, but the version jump is large. The other
session should:

1. Read the GDAL NEWS/changelog for 3.10, 3.11, 3.12 and 3.13, looking for
   behavior changes that could affect geocal, EMIT, ECOSTRESS or AFIDS. Areas
   to check (these are leads to look into, not known problems):
   - **Other new multithreading**: `GDAL_NUM_THREADS` defaults, multithreaded
     GTiff/COG reading and writing, `gdalwarp` and overview generation, and
     whether any of them can end up calling the VICAR plugin or VICAR RTL from
     more than one thread.
   - **Changes in gdalbuildvrt / VRT / gdal_translate**: resampling
     (`-r average` in VRTs and on half-covered pixels), `-te`/`-tr`
     rounding and alignment, nodata and mask handling, how "empty" sources are
     treated. `create_subset_file` relies on all of these.
   - **Driver choice by extension**: GDAL now warns
     `Several drivers matching img extension. Using HFA` when writing `*.img`
     without `-of`. Look for geocal or EMIT code that writes `.img` without
     naming a driver and expects VICAR.
   - **Python bindings**: GDAL 4.0 is moving to exceptions by default, and
     GDAL 3.9 and later emit a FutureWarning when neither `UseExceptions` nor
     `DontUseExceptions` is called. Look for code that checks `None` returns.
   - **PROJ/CRS changes**: axis order, datum ensembles (WGS 84 now shows up as
     an ensemble in `gdalinfo`), and geotransform or half-pixel conventions.
   - **Plugin API/ABI changes**: the plugin's latest commit is "Fixes for
     gdal > 3.12, there were some small api changes". Check that nothing else
     changed in ways that compile but behave differently (for example
     `IRasterIO` signatures and `GDALRasterIOExtraArg`).
2. Write targeted tests in geocal for anything suspicious. Two examples:
   - a C++ or Python unit test of `CartLabMultifile::create_subset_file` on a
     region that spans two VICAR tiles, repeated a few times, checking for
     success and a stable checksum;
   - a test that reads VICAR files through a multi-source VRT with default
     threading.

   Then run the full `make check` and `make installcheck` against GDAL 3.13.
   It would also help to compare outputs (for example EMIT ref images, or
   `create_subset_file` results) between a GDAL 3.9.2 env and a 3.13 env.
3. Write the findings back into this file, or into a new note next to it.

## Follow-up on frenchpeas (2026-11-26)

* **Reproduced without EMIT data**, and it is worse than failures: two BASIC compressed 3000 x 3000 VICAR tiles
  (made with `VicarRasterImage(..., VicarFile::BASIC)`), `gdalbuildvrt` over both, `gdal_translate -srcwin` across
  the join with default threading: of the runs that didn't fail ("not recognized", "double free or corruption"),
  **every one wrote wrong pixels** (checked against the tiles read directly); with `VRT_NUM_THREADS 1` every run
  matched. That read (a 3000 x 2000 window straight from the two-source VRT: over 1 Mpixel, two non-overlapping
  sources) takes GDAL's threaded path; see "When GDAL actually reads VRT sources in parallel" above for when a read
  does. Outputs made through that path with the unfixed code are suspect even when the run succeeded; reads that
  never take it (native resolution subsets, single source VRTs) are not.
* **geocal:** merged into `develop_2_0` (`f86617b37`; there the GDAL steps are library calls, so the fix is a
  `CPLConfigOptionSetter` around the VRT read), with a test (`cart_lab_multifile/create_subset_two_compressed_tiles`,
  2000 x 2000 tiles that fail every time without the fix). Cherry-picked onto `maintain_1.28` (`5e682b843`,
  `fc53baf0b`; the library compiles there).
* **vicar-gdalplugin:** option 1 done on the local branch `rtl-thread-safety` (`d271dac`, not pushed or packaged):
  every `VicarFile` function that calls the RTL holds one process wide recursive mutex (the plugin's unit
  `instance` counter was global and unlocked too), and the driver sets `GDAL_DCAP_RASTER`. Loaded with
  `GDAL_DRIVER_PATH` in place of the installed one, 8 of 8 threaded reads matched the tiles. Since packaged as
  vicar-gdalplugin 1.14 (from `485828a`), and geocal's `env/linux` requires it (`3c1a941ba`). Note geocal's own `VicarFile` calls the RTL directly with its own lock, so a
  process doing both from different threads could still collide; geocal keeps VICAR on its thread safety deny list,
  which avoids that for geocal's threads.
* **Other GDAL changes:** see `gdal_3_10_to_3_13_review.md`. The review first listed the ECOSTRESS and EMIT
  `gdalbuildvrt -separate *.img` + `gdal_translate` command lines (KMZ, browse, maps) as exposed too; the ECOSTRESS
  analysis above shows they aren't (each band of a `-separate` VRT has one source, so the threaded path is never
  taken; PNG and KMZ were identical to the one thread output). 3.13 also resamples in the output buffer type, which
  changes where `create_subset_file`'s `-r average` + `-ot Int16` rounds.
* **ECOSTRESS plan (maintainer, 2026-11-26):** ECOSTRESS is fixed separately: short term, `VRT_NUM_THREADS=1` in its
  environment; longer term, new geocal and vicar-gdalplugin packages (the geocal fix above, the plugin's
  `rtl-thread-safety` branch). The problem is in every GDAL from 3.10 on (EMIT saw it with 3.13.3, ECOSTRESS with
  3.11.5). **Update 2026-11-27 (the "ECOSTRESS V8.03 impact" section above):** ECOSTRESS production wasn't
  exposed: it subsets Landsat band 62 at native resolution, which never takes the threaded path, and its browse and
  KMZ VRTs have one source per band. It would be exposed with a 30 m or 15 m Landsat band (`--landsat-band`, or the
  OSP's `landsat_day_band`/`landsat_night_band`). EMIT was exposed (band 3/4 subset at 2x). Suspect outputs are
  those whose VRT read took the threaded path: a downsampling `create_subset_file` (or another read of at least
  1 Mpixel from a VRT with two or more non-overlapping VICAR sources) with GDAL >= 3.10 and plugin < 1.14.

## Maintainer decision (2026-11-29)

No process wide `VRT_NUM_THREADS=1` in geocal: it would also slow VRT reads of formats that are thread safe,
including ones read by derived classes in other repositories. vicar-gdalplugin >= 1.14, enforced (the pixi envs,
and a run requirement in the geocal conda package), is enough for now. A lock in geocal can't do it: GDAL's VRT
worker threads call the plugin directly. Left for a later look, not scheduled: the plugin's `rtl_mutex()` and
geocal's `serial_io_mutex()` are two locks, so a geocal thread in the RTL and a GDAL worker in the plugin are
not kept apart; one lock in the VICAR RTL library that both take would close that. See the notes of the same
date in `bug_hunt_findings.md` (section 4).
