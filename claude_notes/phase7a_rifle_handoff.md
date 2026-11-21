# The Phase 7a rifle run

Written 2026-11-21 on frenchpeas, for whoever runs this on rifle (Mike, or a Claude session there).

The fourth rifle run (`phase6_rifle_results4.md`) was clean. Since then Phase 7a changed the C++ library in four steps
(commits `ca3ee26e` to the one that adds this file; the plan's "Phase 7a" section and the progress log have the
details):

| Step | Commit | What changed |
|---|---|---|
| 7a.1 | `ca3ee26e` | GDAL handles are owned (`GDALDatasetUniquePtr`, `gdal_dataset_ptr`); datasets closed with `GDALClose` |
| 7a.2 | `4d8f69aa` | FFTW replaced by pocketfft (vendored, `thirdparty/pocketfft`); `Fftw2dForward`/`Fftw2dBackward` renamed `Fft2dForward`/`Fft2dBackward`; `geocal_fftw.h` is now `geocal_fft.h` |
| 7a.3 | `c33e888b` | `RasterImage`'s virtual is `read_into(Lstart, Sstart, RasterView)` (an `mdspan`), not `read_ptr`; `write_from` likewise. `read_ptr`/`write_ptr` stay, non-virtual |
| 7a.4 | `32204025` | `-D_GLIBCXX_ASSERTIONS` in every build, release too (`config/m4_local/geocal_checks.m4`) |

On frenchpeas: `check_all` clean over build-pixi, gcc14, clang, werror and noser, the asan build 215/215 with no
sanitizer reports, python 2058 passed, `make mypy` clean, ECOSTRESS 9 ok.

This run checks it where only rifle can: MSP, AirMSPI (`--with-mspi-shared`), the JPL data, and the downstream
repositories on rifle.

The paths and rules are the same as in `phase6_rifle_handoff.md`. Read its "Where things are on rifle" and "Rules
for the whole run" first. In short:
* keep `LD_LIBRARY_PATH` unset;
* work inside `pixi run` in `build-pixi`;
* don't push anything;
* `make install` is never parallel;
* pass `-p no:randomly` to pytest, so the order is the file order, as in the earlier runs.

**The env:** no `update-env` needed. 7a.2 took `fftw` out of the `pixi.toml` files, but the linux and gcc14 locks
didn't change (FFTW stays in the env as a dependency of the `afids` package).

## 1. Pull

* geocal `develop_2_0` from frenchpeas, up to at least the commit that adds this file.
* ECOSTRESS `geocal_2.0` from frenchpeas, up to `722edbd` (7a.3's `read_into`; before it `35c1cf1`, 7a.1). Without
  them `ecostress_archive_check` fails to compile.

## 2. Reconfigure

`configure.ac` changed (7a.2 dropped the FFTW check, 7a.4 added the assertions). A build in maintainer mode remakes
`configure` and the Makefiles on the next `make`. A build that isn't (check its `config.log` for
`--enable-maintainer-mode`) needs, in its build directory:

```
./config.status --recheck && ./config.status
```

Afterwards `grep GEOCAL_ASSERT_CPPFLAGS Makefile` should show `-D_GLIBCXX_ASSERTIONS`. Do this in
`build-mspi-shared` for sure.

## 3. What is new for rifle to check

* **`_GLIBCXX_ASSERTIONS` in release builds** (7a.4). Code that indexes a `std::vector` out of range, or calls
  `front()`/`back()` on an empty one, now aborts with a libstdc++ message instead of reading wrong memory.
  frenchpeas's tests found none, but the MSP, AirMSPI and JPL data paths only run on rifle. **An abort with
  `Assertion '__n < this->size()' failed` (or similar) is a real bug found, not a problem with the run.** Write down
  the test and the stack (`gdb`, or the core), and fix it if it's small; otherwise put it in the results.
* **The AirMSPI classes** (`lib/Mspi`) compile only with `--with-mspi-shared`. 7a.3 searched them: none overrides
  `read_ptr`, so they should compile unchanged. 7a.1's GDAL changes don't touch them either.
* **MSP** (`IgcMsp`, `lib/Msp`): no 7a change, but rebuilt with the assertions.

## 4. build-pixi (MSP, ISIS, JPL data)

1. Run `script/check_all.sh --clean build-pixi`. Expect 215/215 C++ tests, ECOSTRESS 9 ok, the warnings step 0 new,
   lint clean.
2. Run `make install`.
3. Run the python tests as plain `pytest -p no:randomly` from `python/`, as before, writing `rifle7a_pytest.xml`.
   Compare with `phase5_baseline/rifle_pytest.xml` using `script/phase6_pytest_expected.txt` (7a.2's test changes
   have entries there).
4. Run `make mypy` in `python/`.

The ISIS `--run-manual` tests don't need running: no 7a step touched the ISIS path.

## 5. build-mspi-shared (AirMSPI)

1. Reconfigure (step 2), then run `script/check_all.sh --clean build-mspi-shared`. Expect the C++ tests to pass and
   the warnings step to say 0 new.
2. Run `make install`, then the python tests with the preload, as before, writing `rifle7a_mspi_shared_pytest.xml`.
   Compare as before. The 3 known preload failures are expected.

## 6. Downstream repositories on rifle

frenchpeas checked ECOSTRESS and framework (neither uses FFTW or the `Fftw2d*` names; ECOSTRESS's one `read_ptr`
override is converted). The others are only on rifle (maia-misc-tools, and any other project built on geocal 2.0
there, such as oco3-level1 or a `use-geocal-skeleton` project). In each, search for:

```
grep -rn -E "Fftw2d|geocal_fftw\.h|read_ptr|write_ptr" --include=*.h --include=*.cc --include=*.py --include=*.i .
```

* `Fftw2dForward`/`Fftw2dBackward`, `geocal_fftw.h`: rename to `Fft2dForward`/`Fft2dBackward`, `geocal_fft.h`
  (python too: `from geocal import Fft2dForward`). Behavior is the same (unnormalized, same array shapes).
* A C++ class deriving from `RasterImage` that overrides `read_ptr` no longer compiles: rename it to
  `void read_into(int Lstart, int Sstart, const GeoCal::RasterView& Res) const override`. `Res` is a strided
  `mdspan`, `Res[i, j]`, size `Res.extent(0)` x `Res.extent(1)`. `GeoCal::raster_view_blitz(Res)` gives a
  `blitz::Array<int, 2>` on the same memory, and `GeoCal::read_contiguous(Res, f)` hands a contiguous buffer to a
  C reader. ECOSTRESS `722edbd` is a worked example. A `write_ptr` override becomes `write_from(int Lstart, int Sstart, const GeoCal::ConstRasterView& V)` (or
  `ConstRasterViewDouble` for doubles); a class that overrides only one of the two adds
  `using RasterImage::write_from;`, or the override hides the other.
  Callers of `read_ptr`/`write_ptr` need no change.
* A dataset handed to `GdalRasterImage` or `Gdal<T>` as a `shared_ptr<GDALDataset>`: make it with
  `GeoCal::gdal_dataset_ptr(ds)` (closes with `GDALClose`), not `std::shared_ptr<GDALDataset>(ds)`.

Don't change those repositories as part of this run unless asked. List what you find, with file and line, in the
results, and say whether each still builds.

## 7. What to send back

Write it to `claude_notes/phase7a_rifle_results.md` and commit it on rifle, with any fixes. Include:
* the commits, with their hashes;
* each check's numbers and the `compare_pytest` "Unexpected" sections;
* any `_GLIBCXX_ASSERTIONS` abort, with its test and stack;
* the downstream search results (§6);
* anything skipped or worked around.

Frenchpeas then merges the `rifle` branch. After that, the next fix batch (Phase 10 findings 21 to 23) and Phase 8.
