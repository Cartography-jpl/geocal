# Env update 2026-11-29: afids packages rebuilt without /opt leaks

Done by the modernization session (geocal-repo-8a), following `third_party_testing_plan.md` sections 4 and 7 by
hand, with `script/bug_hunt/env_compare.sh`. geocal commit `999fb817d` in both envs.

## What changed

| Env | Change |
|---|---|
| default (`env/linux`, `build-pixi`) | afids 1.27 `_5`→`_6`, afids-carto 1.06 `_3`→`_4`, afids-xvd 1.06 `_3`→`_4`, itcl 4.2.2 `_5`→`_6`, libblitz 1.0.2 `_1002`→`_1003` (pin in `pixi.toml`), tix 8.4.3 `_6`→`_7`, vicar 1.14 `_3`→`_4`, vicar-gdalplugin 1.14 `_2`→`_3`, vicar-rtl 1.11 `_3`→`_4`. Nothing else (`pixi update` of these nine) |
| `env/gcc14` (`build-gcc14`) | the same nine (the plugin's gcc14 build `h7796b38_2`→`_3`) |
| `env/newest` | the libblitz pin only (no lock) |
| `env/osx`, `env/abi3` | not changed |

## What the changes are (section 7)

Build numbers only: the same versions and sources. afids-conda-package `d07244a` ("Clean up leaks for outside
conda environment"): the packages' configure no longer finds anything in `/opt/afids`, `/opt/afids_support` or
the system directories (the shared m4 macros, the same fix as geocal's `999fb817d`), and libblitz is configured
`--disable-fortran` (Fortran is only for Blitz's benchmarks; it found the system `gfortran`). Nothing in them is
expected to change geocal's results.

The packages' `carto.pc` and `vicar-rtl.pc` still have `-R${libdir}`; the rpath free ones (vicar-rtl `3ae50d3`,
afids-carto `fdad20a`) come with the next rebuild. geocal strips rpaths from `geocal.pc` either way.

## Comparison (section 4)

`build-pixi` (old env) against `build-envnew2` (new env, made beside it), geocal `999fb817d` built and installed
in each:

| | old env | new env |
|---|---|---|
| `make check` | 222 pass | 222 pass |
| `make installcheck` | 2153 passed, 287 skipped | 2153 passed, 287 skipped |
| `env_compare.sh`: CSPICE numbers (35 lines) | | SAME |
| `env_compare.sh`: program runs (24 commands) | | 0 differ |
| `env_compare.sh`: file checks (632) | 23 failed | the same 23 (Phase 10 findings), files SAME |

A first try failed one C++ suite in the new env (SPICE `NOSUCHFILE` for the leap second kernel). That was the
side by side env's setup, not the packages: copying only `pixi.toml` left out the local
`run-post-link-scripts = "insecure"` setting that `env/Makefile` makes, so afids-data's post-link script didn't
run and `$SPICEDATA/geocal.ker` kept rattler-build's path (split over `+` continued lines, so conda's prefix
replacement never matched it either). With the setting and afids-data reinstalled, everything passes (above).
`env/README.md` notes this.

Adopted: `env/linux` and `env/gcc14` locks, the libblitz pin in all three manifests. build-pixi, build-asan and
build-tsan rebuilt on it: build-pixi check 222/222, installcheck 2153 passed; build-asan check 222/222; build-tsan check 220/2 (generic_object_map and boost_pcall, as always under plain `make check`), `script/tsan_check.sh` all ok.
