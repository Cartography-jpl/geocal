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
- **ECOSTRESS is probably hit harder than EMIT.** ECOSTRESS scenes are about
  400 km across, so most of them span several 5x5 degree Landsat tiles.
- **The LWM tiles did not reproduce the problem.** A 3x3 block of LWM tiles
  gave the correct checksum in 4 of 4 default runs. Those tiles are
  `COMPRESS='NONE'`, while the Landsat tiles are `COMPRESS='BASIC'`. This
  suggests the unsafe state is in the BASIC decompression path of the RTL or
  plugin, which is a useful lead for the plugin fix. Four runs don't prove
  that uncompressed reads are safe, though.
- **Fix for ECOSTRESS.** Use a geocal with commit `1c76384b6`
  (`geocal-cartlab-subset-fix`). As a stopgap, export `VRT_NUM_THREADS=1`
  in the environment. Earlier ECOSTRESS runs made with GDAL >= 3.10 may
  contain silently corrupted reference images.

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
  matched. So multi-tile outputs made with the unfixed code are suspect even when the run succeeded.
* **geocal:** merged into `develop_2_0` (`f86617b37`; there the GDAL steps are library calls, so the fix is a
  `CPLConfigOptionSetter` around the VRT read), with a test (`cart_lab_multifile/create_subset_two_compressed_tiles`,
  2000 x 2000 tiles that fail every time without the fix). Cherry-picked onto `maintain_1.28` (`5e682b843`,
  `fc53baf0b`; the library compiles there).
* **vicar-gdalplugin:** option 1 done on the local branch `rtl-thread-safety` (`d271dac`, not pushed or packaged):
  every `VicarFile` function that calls the RTL holds one process wide recursive mutex (the plugin's unit
  `instance` counter was global and unlocked too), and the driver sets `GDAL_DCAP_RASTER`. Loaded with
  `GDAL_DRIVER_PATH` in place of the installed one, 8 of 8 threaded reads matched the tiles. Remaining: package it
  and require that version in the envs. Note geocal's own `VicarFile` calls the RTL directly with its own lock, so a
  process doing both from different threads could still collide; geocal keeps VICAR on its thread safety deny list,
  which avoids that for geocal's threads.
* **Other GDAL changes:** see `gdal_3_10_to_3_13_review.md`. In short, the VRT threading also reaches ECOSTRESS and
  EMIT `gdalbuildvrt -separate *.img` + `gdal_translate` command lines (KMZ, browse, maps), which only the plugin
  fix covers; and 3.13 resamples in the output buffer type, which changes where `create_subset_file`'s
  `-r average` + `-ot Int16` rounds.
* **ECOSTRESS plan (maintainer, 2026-11-26):** ECOSTRESS is fixed separately: short term, `VRT_NUM_THREADS=1` in its
  environment; longer term, new geocal and vicar-gdalplugin packages (the geocal fix above, the plugin's
  `rtl-thread-safety` branch). The problem is in every GDAL from 3.10 on (EMIT saw it with 3.13.3, ECOSTRESS with
  3.11.5). The environment variable also covers the `gdalbuildvrt` + `gdal_translate` command lines, which the
  geocal fix doesn't. Treat reference and browse images made with GDAL >= 3.10 from VICAR tiles (BASIC compressed
  ones at least) as suspect.
