# The rifle run after Phase 8 step 8.5

Written 2026-11-24 on frenchpeas, for whoever runs this on rifle (Mike, or a Claude session there).

The Phase 7a rifle run (`phase7a_rifle_results.md`, at `67c3acef9`) was clean. Since then:

| Work | Commits | What changed |
|---|---|---|
| Phase 10 findings 24, 25 and fix batches 2, 2b, 2c; rules library synced from the skeleton | `f05fe07ca` to `b87d0aceb` | bug fixes (details in the progress log; old-code fixes went to `maintain_1.28` as backport batch 7, `e0d44d2c6`) |
| Phase 8 steps 8.1 to 8.4 | `c9790ddfe` to `e75c54d67` | TSan build and `tsan_check.sh`; `ThreadPool` waits for a second caller; one time initialization; per object random generators; one process wide SPICE lock; `add_kernel` no longer changes directory |
| Phase 8 step 8.5a and 8.5 groups 1 to 9 | `43f76449f` to `6982ce769` | the read only paths made safe for several threads: lazy caches locked, filled eagerly or kept per thread (`PerThread<T>`); `OgrWrapper` clones GDAL's transformations per thread; `image_coordinate_jac_parm_fd` no longer `const`; IGC collections make their connections up front |

On frenchpeas, at `6982ce769`, the check was clean: `check_all.sh --clean` over build-pixi, gcc14, clang, werror
and noser; install and installcheck (2122 passed, 287 skipped); ASan+UBSan 216 of 216; TSan on its 27 suites.

This run checks what only rifle can. Phase 8 changed MSP, AirMSPI, SPICE and HDF code that frenchpeas builds
without MSP, MSPI-Shared, Mars kernels or the JPL data. The AirMSPI part of 8.5 group 6 was written on frenchpeas
**without being built** (maintainer's choice), so this is its first compile.

The paths and rules are the same as in `phase6_rifle_handoff.md`. Read its "Where things are on rifle" and "Rules
for the whole run" first. In short:
* keep `LD_LIBRARY_PATH` unset;
* work inside `pixi run` in `build-pixi`;
* don't push anything;
* never run `make install` in parallel;
* pass `-p no:randomly` to pytest.

**The env:** no `update-env` needed. No `pixi.toml` or lock file changed.

## 1. Pull

* geocal `develop_2_0` from frenchpeas, up to at least the commit that adds this file.
* ECOSTRESS `geocal_2.0`: unchanged since the last run (`722edbd`); `ecostress_archive_check` compiled and
  passed against it on frenchpeas.
* Optionally `maintain_1.28` up to `e0d44d2c6` (backport batch 7), if rifle doesn't have it yet. This run doesn't
  test it.

## 2. Reconfigure

`config/m4_local/geocal_checks.m4` changed in 8.1, adding `--enable-sanitizers=thread`, and so did several `.am`
files. A build in maintainer mode remakes everything on the next `make`. A build that isn't in maintainer mode
needs this in its build directory (check its `config.log` for `--enable-maintainer-mode`):

```
./config.status --recheck && ./config.status
```

Do this in `build-mspi-shared` for sure. Run with `--clean` anyway: this is a milestone run.

## 3. What is new for rifle to check

* **The AirMSPI classes (`lib/Mspi`, `--with-mspi-shared`), first compile after 8.5 group 6:**
  * `AirMspiOrbit`: one mutex for the GDAL dataset, the tile slots and the orbit data cache.
  * `AirMspiIgcCollection`: the lazy IGC fill under a mutex.
  * `AirMspiL1b1File`: row numbers read once with `std::call_once`.
  * `MspiGimbal`: the rotation is computed whenever the angles change, and `read_config_file` now notifies.

  A compile error here is expected to be small; fix it, and say so in the results. Then the AirMSPI C++ and python
  tests must give the same answers as in the last run.
* **SPICE (8.4), with rifle's kernels:**
  * Every CSPICE call goes through one lock.
  * `add_kernel` no longer changes directory. A meta-kernel with relative names is loaded through a temporary copy
    with absolute names.

  Two behavior changes:
  * `kernel_loaded` needs the absolute name for kernels loaded that way.
  * A meta-kernel loaded by another meta-kernel must use absolute names; `add_kernel` now throws if it doesn't.

  rifle's real meta-kernels (Mars, the `SPICEDATA` ones) are the test. **A failure loading a real meta-kernel is
  important: write down the kernel file and the error.**
* **MSP (`IgcMsp`, `RefractionMsp`):** `RefractionMsp` no longer keeps intermediate values in the object (8.5
  group 1). The MSP tests must give the same answers.
* **IGC collections** (`IgcCollectionOrbitData`, `IgcCollectionRollingShutter`, 8.5 group 9) make every image's
  connection when built or loaded, which evaluates the orbit for each image. Construction and `add_image` now
  throw for a time outside the orbit. A load doesn't throw; only the bad image's connection does. Watch the
  JPL-data and SBA python tests for new errors here.
* **`OgrWrapper` (8.5 group 7)** keeps its own copy of the spatial reference and clones transformations per
  thread. The projected map tests with JPL data exercise it.

## 4. build-pixi (MSP, ISIS, JPL data)

1. Run `script/check_all.sh --clean build-pixi`. Expect 216/216 C++ tests, ECOSTRESS 9 ok, the warnings step 0 new,
   and lint clean.
2. Run `make install`.
3. Run the python tests as plain `pytest -p no:randomly` from `python/`, writing `rifle8_pytest.xml`. Compare it
   with `phase5_baseline/rifle_pytest.xml` using `script/phase6_pytest_expected.txt`. New tests since the last run
   show up as passing where the baseline has none; list anything else.
4. Run `make mypy` in `python/`.
5. Optional: the 27 TSan suites, if a TSan build on rifle is easy. Configure a separate `build-tsan`, inside
   `build-pixi`'s env, with `--enable-sanitizers=thread --without-documentation` and its own `--prefix`, as on
   frenchpeas (`script/tsan_check.sh` builds what it needs). Then, from the source tree, run
   `script/tsan_check.sh -j 20 /ldata/smyth/geocal-build/build-tsan@/ldata/smyth/geocal-build/build-pixi/pixi.toml`. frenchpeas runs them clean, but without the MSP and AirMSPI
   paths. Skip it if setting this up is more than a few minutes.

The ISIS `--run-manual` tests don't need running, because no Phase 8 or Phase 10 step touched the ISIS path.

## 5. build-mspi-shared (AirMSPI)

1. Reconfigure (step 2), then run `script/check_all.sh --clean build-mspi-shared`. Expect the build to succeed (the
   first compile of group 6's AirMSPI code), the C++ tests to pass, and the warnings step to say 0 new.
2. Run `make install`, then the python tests with the preload, as before, writing `rifle8_mspi_shared_pytest.xml`.
   Compare as before. The 3 known preload failures are expected.

## 6. Downstream repositories on rifle

frenchpeas checked ECOSTRESS: `ecostress_archive_check` compiles all 21 of its sources and passes. The other
repositories are only on rifle: maia-misc-tools, oco3-level1, any `use-geocal-skeleton` project. In each, search:

```
grep -rn -E "image_coordinate_jac_parm_fd|const_cast<.*Ogr|->transform\(\)|inverse_transform\(\)|check_lazy_evaluation|orbit_data_map|set_random_seed|kernel_loaded|SpiceUsr\.h|f_r\(|IgcCollectionOrbitData|IgcCollectionRollingShutter|wait_tasks_finish|add_task" --include=*.h --include=*.cc --include=*.py --include=*.i .
```

* An override of `image_coordinate_jac_parm_fd`: remove `const` and mark it `override` (without `override`, one
  left `const` silently stops being called).
* `OgrWrapper::transform()` and the other three accessors return non-const pointers now; drop any `const_cast`.
* A class derived from `OrbitQuaternionList` that fills entries lazily must read an entry only after
  `check_lazy_evaluation`, and must not change `orbit_data_map` after its constructor.
* `set_random_seed` affects only objects created after it; use `random_seed(S)` on an existing object.
* C++ code that calls CSPICE directly should hold `SpiceHelper::spice_lock()`.
* `kernel_loaded` with a relative name from a meta-kernel now needs the absolute name.
* `RefractionMsp::f_r` is no longer public.
* IGC collections throw at construction or `add_image` for a time outside the orbit.
* `ThreadPool::add_task` or `wait_tasks_finish` from a second thread still throws; `parallel_row_blocks` callers
  now wait instead.

The full list is in `git diff 67c3acef9..HEAD -- RELEASE_NOTES_2.0.md`. Don't change those repositories as part of
this run unless asked. List what you find, with file and line, in the results, and say whether each still builds.

## 7. What to send back

Write the results to `claude_notes/phase8_rifle_results.md` on rifle, with any fixes (stage them, or commit them
on a `rifle` branch for frenchpeas to merge, as last time). Include:
* the commits, with their hashes;
* each check's numbers and the `compare_pytest` "Unexpected" sections;
* how the AirMSPI compile went, and any fix it needed;
* any SPICE meta-kernel that failed to load, with the error;
* the downstream search results (§6);
* anything skipped or worked around.

frenchpeas then merges the results and moves on to step 8.6 (opt-in marking).
