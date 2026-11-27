# The rifle run after Phase 8 step 8.8

Written 2026-11-26 on frenchpeas, for whoever runs this on rifle (Mike, or a Claude session there).

The plan put the next rifle run at 8.10, the Phase 8 close. The maintainer moved it up (2026-11-26): steps 8.6 to
8.8 changed a lot that frenchpeas can't compile or run (the MSPI-Shared parts of the AirMSPI classes, MSP and HDF
paths, the JPL data), and a compile break there shouldn't wait through 8.9.

The last rifle run (`phase8_rifle_results.md`, merged as `c419e594f`) was clean. Since then:

| Work | Commits | What changed |
|---|---|---|
| 8.6, opt-in thread safety marking | `0f7d76010` to `f85dd82ea` | `thread_safety()` per object (`THREAD_SAFE`, `NOT_THREAD_SAFE`), marked per class; `IgcMapProjected::read_double_parallel`; parallel calls on an unmarked object run serially |
| 8.7, file names and copies | `2258612be` to `e859f21b7` | `ArchivePath`: relative file names in archives are relative to the archive's directory, without `chdir` (C++ and `read_shelve`); `per_thread_copy` and a third level, `COPYABLE` |
| 8.8, files and tiles from threads | `981c39200` to `ec4c4314c` | read only `TiledFile`s share a tile cache between threads (`SharedTileCache`); a lock per GDAL dataset, read only GDAL images and DEMs marked thread safe (not for the HDF, VICAR, netCDF, KEA, BAG, VRT drivers); `RasterMultifile` (`SrtmDem`, ...) read from threads; `CalcRaster::calc` takes the output array (an API change ECOSTRESS follows); two per pixel contention points removed |
| 8.9 so far | `b6e1f34eb` to `d68b40462` | projected DEM heights without a round trip through latitude and longitude (`CoordinateConverter::native_coordinate`, a new virtual); `RasterImage::reader()`, a per row reader (kept, maintainer 2026-11-26), used by `IgcMapProjected` and `GeometricModelImage` |

The details are in `claude_notes/modernization_progress_log.md` and `claude_notes/phase8_threading_plan.md`; the
user visible changes in `git diff c419e594f..HEAD -- RELEASE_NOTES_2.0.md`.

On frenchpeas, at `9953e7547` (the end of 8.8), the full check was clean: `check_all.sh --clean` over build-pixi,
gcc14, clang, werror and noser (222 of 222 suites each, warnings 0 new, golden and ECOSTRESS ok, format and lint
ok); install and installcheck (2145 passed, 287 skipped); ASan+UBSan 222 of 222; TSan on its 33 suites. The 8.9
commits after it passed `make check` (222 of 222), the golden test, lint, and TSan on the suites they touch.

The paths and rules are the same as in `phase6_rifle_handoff.md`. Read its "Where things are on rifle" and "Rules
for the whole run" first. In short:
* keep `LD_LIBRARY_PATH` unset;
* work inside `pixi run` in `build-pixi`;
* don't push anything;
* never run `make install` in parallel;
* pass `-p no:randomly` to pytest.

**The env:** no `update-env` needed. No `pixi.toml` or lock file changed.

## 1. Pull

* geocal `develop_2_0` from frenchpeas, up to at least the commit that adds this file. (frenchpeas has uncommitted
  8.9 work in progress; it isn't part of this run.)
* ECOSTRESS `geocal_2.0` from frenchpeas, up to `c2156b2` ("CalcRaster::calc takes the output array"). Without it
  `ecostress_archive_check` doesn't compile against this geocal.

## 2. Reconfigure

`config/m4/ac_blitz_threadsafe.m4` and several `.am` files changed (new headers and test suites). A build in
maintainer mode remakes everything on the next `make`. One that isn't needs this in its build directory (check its
`config.log` for `--enable-maintainer-mode`):

```
./config.status --recheck && ./config.status
```

Do this in `build-mspi-shared` for sure. Run with `--clean` anyway: this is a milestone run.

## 3. What is new for rifle to check

* **The AirMSPI classes (`lib/Mspi`, `--with-mspi-shared`).** 8.6 to 8.8 changed `AirMspiOrbit`,
  `AirMspiIgcCollection`, `AirMspiL1b1File` (thread safety marks; `AirMspiL1b1File` is a `TiledFile` with its own
  tiles, and its `clear_tile` must still work now that `TiledFile` has a shared tile mode), and marked `UsgsDem` and
  `Srtm90mDem`. Only the parts frenchpeas compiles without MSPI-Shared were built here. A compile error is expected
  to be small: fix it, and say so in the results. Then the AirMSPI C++ and python tests must give the same answers
  as last time. First thing to look at: the new test `air_mspi_igc_collection/empty_base_directory`.
* **GDAL drivers that aren't thread safe.** `GdalRasterImage` and `GdalDem` opened read only report
  `thread_safety()` `THREAD_SAFE`, except for the drivers on the deny list (VRT, DERIVED, VICAR, HDF4, HDF4Image,
  HDF5, HDF5Image, netCDF, KEA, BAG). Check on rifle's data that an HDF file and a VICAR file opened through GDAL
  report `NOT_THREAD_SAFE` (in python these are module functions, not methods:
  `geocal.thread_safety(GdalRasterImage(fname))`, and `geocal.thread_unsafe_reason(...)` names the driver), and that
  the python tests reading them still pass.
* **Real data from threads (new; frenchpeas has only synthetic data for these):**
  * `SrtmDem` on the real tiles under `ELEV_ROOT`, read from threads: the files that match their cells, and the one
    pixel overlaps between tiles.
  * A threaded `IgcMapProjected` on a real image.

  One check covers both: an `IgcMapProjected` over a real image with an `SrtmDem` (python or a short C++ program),
  `read_double` against `read_double_parallel` with `ThreadPool` at 8 threads. The arrays must be equal (exactly,
  or to 1e-11 m in a height if the DEM is read through a projected map: two objects for the same file differ by
  that much). Record the times at 1, 2, 4 and 8 threads.
* **MSP and HDF code** wasn't changed by 8.6 to 8.9 beyond marks; the MSP and HDF tests must give the same answers.
* **`CalcRaster` python subclasses:** the `calc(self, lstart, sstart)` plus `self.data` protocol still works (a
  test covers it), but the JPL-data and SBA python tests that use such classes are the real check.

## 4. build-pixi (MSP, ISIS, JPL data)

1. Run `script/check_all.sh --clean build-pixi`. Expect all C++ suites to pass (222 on frenchpeas), ECOSTRESS 9 ok,
   the warnings step 0 new, and lint clean.
2. Run `make install`.
3. Run the python tests as plain `pytest -p no:randomly` from `python/`, writing `rifle9_pytest.xml`. Compare it
   with `phase5_baseline/rifle_pytest.xml` using `script/phase6_pytest_expected.txt`, and with last run's
   `rifle8_pytest.xml`. New tests since the last run show up as passing where the baseline has none; list anything
   else.
4. Run `make mypy` in `python/`.
5. **TSan (asked for this time; skipped last time).** 8.8 is mostly threaded code, and the MSP and AirMSPI paths
   have never run under TSan. Configure a separate `build-tsan`, inside `build-pixi`'s env, with
   `--enable-sanitizers=thread --without-documentation` and its own `--prefix`, as on frenchpeas. Then, from the
   source tree, run
   `script/tsan_check.sh -j 20 /ldata/smyth/geocal-build/build-tsan@/ldata/smyth/geocal-build/build-pixi/pixi.toml`
   (33 suites; frenchpeas runs them clean). A TSan report in a third-party library goes in `script/tsan.supp` only
   with a comment saying why it is benign; one in geocal is a finding: write down the suite and the report.
6. The real-data checks of §3.

The ISIS `--run-manual` tests don't need running: no step since the last run touched the ISIS path.

## 5. build-mspi-shared (AirMSPI)

1. Reconfigure (step 2), then run `script/check_all.sh --clean build-mspi-shared`. Expect the build to succeed, the
   C++ tests to pass, and the warnings step to say 0 new.
2. Run `make install`, then the python tests with the preload, as before, writing `rifle9_mspi_shared_pytest.xml`.
   Compare as before. The 3 known preload failures are expected.

## 6. Downstream repositories on rifle

frenchpeas checked ECOSTRESS (`c2156b2` follows the `CalcRaster::calc` change; `ecostress_archive_check` compiles
all 21 of its sources and passes). The others are only on rifle: maia-misc-tools, oco3-level1, any
`use-geocal-skeleton` project. In each, search:

```
grep -rn -E "public CalcRaster|CalcRasterMultiBand|void calc\(int|->data\b|DirChange|unchecked_read_double|public CoordinateConverter|native_coordinate|thread_safety|GEOCAL_THREAD_SAFE|write_ptr|TiledFile|file_name\(\)" --include=*.h --include=*.cc --include=*.py --include=*.i .
```

* A C++ `CalcRaster` subclass: `calc(int Lstart, int Sstart)` filling the `data` member is now
  `calc(int Lstart, int Sstart, blitz::Array<double, 2>& Res)` filling `Res` (`CalcRasterMultiBand`: a 3 dimensional
  `Res`); `data` is gone. It is a compile error, so it can't be missed. Python subclasses need no change.
* A subclass of `GdalRasterImage` (or another `RasterImageTiledFile`) that overrides `unchecked_read_double` must
  also override `reader()`; otherwise a reader returns the file's values.
* A C++ `CoordinateConverter` subclass: no source change (the new virtual has a default), but it must be rebuilt.
* `DirChange` is gone (archive reads don't change directory); relative names in archives resolve against the
  archive's directory.
* Classes are `NOT_THREAD_SAFE` unless marked, so a downstream class used in a parallel call runs serially. That
  is correct, only slower; marking is opt-in (release notes, "Thread safety is marked per class").
* Writing to a read only GDAL image (or `TiledFile`) now throws at the write, not later.

Don't change those repositories as part of this run unless asked. List what you find, with file and line, in the
results, and say whether each still builds.

## 7. What to send back

Write the results to `claude_notes/phase8_rifle_results2.md` on rifle, with any fixes (stage them, or commit them
on a `rifle` branch for frenchpeas to merge, as last time). Include:
* the commits, with their hashes;
* each check's numbers and the `compare_pytest` "Unexpected" sections;
* how the AirMSPI compile went, and any fix it needed;
* the TSan results (suites, and any report);
* the real-data checks: the GDAL HDF and VICAR marks, the SRTM and `IgcMapProjected` comparison and its times;
* the downstream search results (§6);
* anything skipped or worked around.

frenchpeas merges the results and goes on with step 8.9.
