# Phase 6: the third rifle run (after the re-review's fixes)

Written 2026-11-19 on frenchpeas, for whoever runs this on rifle (Mike, or a Claude session there).

The second rifle run (`phase6_rifle_results2.md`, merged on frenchpeas) ran at `a506a80b`. That was before the fixes
of the re-review of review pass 2 (`code_review_pass2_rereview_2026-11-18.md` §8, commits `ba2cdff0` to `6d4c6d94`).
Those fixes changed the rules library that `msp_nb.cc` also uses, about 40 library files, and many bindings. This
short run checks them where only rifle can.

The paths and rules are the same as in `phase6_rifle_handoff.md`. Read its "Where things are on rifle" and "Rules
for the whole run" first. In short:
* keep `LD_LIBRARY_PATH` unset;
* work inside `pixi run` in `build-pixi`;
* don't push anything;
* `make install` is never parallel.

## 1. Pull

* geocal `develop_2_0` from frenchpeas, up to at least the commit that adds this file.
* Optional: `maintain_1.28` from frenchpeas, which brings backport batches 4 (`10e2f0de`) and 5 (`4a3ba257`).

## 2. Update the env and reinstall

The env now has `hypothesis` and `pytest-randomly`, for Phase 10 (`env/linux/pixi.toml` and its lock). Only these
and `sortedcontainers` were added; no other package changed version.

```
make -C /ssdata/smyth/geocal-repo/env update-env     # updates build-pixi's env
cd /ldata/smyth/geocal-build/build-pixi
pixi run make install                                # needed: update-env drops the editable geocal (CLAUDE.md gotcha 9)
```

`pytest-randomly` shuffles the test order by default. Add `-p no:randomly` to the pytest commands below, so this run
compares like for like with the earlier ones.

## 3. `lib/Msp/msp_nb.cc`

The `Msp` class was the one bound class still without `nb::dynamic_attr()` and `nb::is_weak_referenceable()`.
Frenchpeas added them (it can't build `msp_nb.cc`), so this run's build, lint and MSP tests are their check. Also
check in python that `weakref.ref(msp)` works and `msp.x = 1` is kept, for an `Msp` the MSP tests create.

## 4. build-pixi (MSP, ISIS, JPL data)

1. Run `script/check_all.sh --clean build-pixi`. Expect 214/214 C++ tests, ECOSTRESS 9 ok, and lint clean.
2. Run `make install`.
3. Run the python tests as plain `pytest` from `python/`, as in the second run, writing `rifle3_pytest.xml`.
   Compare with `phase5_baseline/rifle_pytest.xml` using `script/phase6_pytest_expected.txt`. The new
   `review_pass2_rereview_test.py` has an entry there.
4. Run `make mypy` in `python/`.

The ISIS `--run-manual` tests don't need running again: none of the re-review's fixes touch them.

## 5. build-mspi-shared (AirMSPI)

1. Run `script/check_all.sh --clean build-mspi-shared`. It now has a warnings baseline, so the warnings step
   should say 0 new.
2. Run `make install`, then the python tests with the preload, as before, writing `rifle3_mspi_shared_pytest.xml`.
   Compare as before. The 3 known preload failures are expected.

## 6. What to send back

Write it to `claude_notes/phase6_rifle_results3.md` and commit it on rifle, with any fixes. Include:
* the commits, with their hashes;
* each check's numbers and the `compare_pytest` "Unexpected" sections;
* anything skipped or worked around.

Frenchpeas then merges the `rifle` branch. After that comes the `nanobind-1` tag.
