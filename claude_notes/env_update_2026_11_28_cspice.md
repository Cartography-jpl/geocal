# Env update 2026-11-28: new afids packages, conda-forge cspice

Done at the maintainer's request by the Phase 10 session, following `third_party_testing_plan.md` sections 4
and 7 by hand (the scripts of step F14 don't exist yet). geocal commit `b95c3c8ea` plus this change.

## What changed

| Env | Change |
|---|---|
| default (`env/linux`, `build-pixi`) | afids 1.27 `_5`, afids-carto and afids-xvd `_3`, afids-data `_2`, vicar `_3`, vicar-rtl `_3`, vicar-gdalplugin 1.14 `hb0f4dca_2` (rev `5652ec3`), itcl `_5`, tix `_6`, pynitf `_3`; `cspice` 67 from conda-forge in, the channel's `spice` 67.0 out. No longer pulled in by afids: `blas`, `blas-devel`, `openblas` (`libopenblas` stays), `expat` (`libexpat` stays), `gettext*`, `libasprintf*`, `libgettextpo*`, `libtirpc`, `tkheader`, `xorg-libxpm`. Nothing else moved (`pixi update` of the afids packages only). GDAL 3.13.3, Boost 1.92 as before |
| `env/gcc14` (`build-gcc14`) | The same afids packages, with the gcc14 build of the plugin (`h7796b38_2`, GDAL 3.11). The new packages' pins moved a few more: fftw 3.3.10 to 3.3.11, lerc 4.0 to 4.3, libtiff 4.7.1 to 4.7.2, openssl 3.5.4 to 3.6.5, ncurses 6.5 to 6.6, libgfortran 15 to 16, three xorg libraries; the `boost` metapackage and `libboost-python` are gone (`libboost-devel` 1.84 stays). GDAL 3.11.5 and Boost 1.84 as before |
| `env/newest` | manifest only (no lock) |
| `env/osx` | not changed: no osx afids packages yet, and it can't be solved from frenchpeas |
| `env/abi3` | python only, nothing to change |

geocal: `config/m4/ac_spice.m4` (and `configure`) look for the SPICE headers in `include/cspice` as well as
`include`. The macro is shared with the other projects, so the change has to go upstream.

## What the changes are (section 7)

* **cspice**: the same toolkit, N67, built by conda-forge as a shared library (`libcspice.so.67`) where the
  channel's package had a static `cspice.a`; headers in `include/cspice`. `libgeocal` now has a run time
  dependency on `libcspice.so.67`. The wheel bundles it through the `ldd` closure: checked by the
  modernization session with `make wheel` in `build-nocarto` (`libcspice-<hash>.so.67` is in the wheel; the
  container tests pass, 1958 with python 3.13 and with 3.14).
* **vicar-gdalplugin** `485828a` to `5652ec3`: Boost calls replaced by the standard library (`bf1f3a6`), then
  three commits of edge case bug fixes (`7b5ba5c`, `ea7983f`, `5652ec3`). The package has no Boost dependency.
* **afids, vicar-rtl and the rest**: rebuilds with dependencies cleaned up (no Boost, `cspice`).

## Does the gcc14 build of the plugin stay?

Yes. It was made because of Boost; it is now needed because of GDAL. A plugin package is built for one GDAL
minor version (`libgdal >=3.13.3,<3.14` for the usual one), and the gcc14 environment can't have GDAL 3.13:
conda-forge's `libboost` 1.84 needs icu 75 and GDAL 3.13 a newer icu (tried: `pixi lock` of `env/gcc14` with
`libgdal = "3.13.*"` fails on icu).

## Old against new (section 4)

The new default environment was first built beside the old one (`geocal-build/build-envnew`), geocal at the
same commit in both.

| Check | Result |
|---|---|
| `make check` | 222 of 222 in both (the ECOSTRESS archive check included) |
| `make installcheck` | 2153 passed, 287 skipped in both |
| `script/bug_hunt/bin_compare.py`: 24 runs of 10 programs, the files they write read back | no difference |
| `script/bug_hunt/conform_files.py`: 632 checks, every element type and driver written and read back (VICAR through the plugin), multiband files, tile sizes | identical result files (the 23 failures are findings 51 and 52, the same in both) |
| Numbers through CSPICE (times with leap seconds, ECR to ECI and back, sub solar point, solar distance, Kepler and TLE orbit positions and attitude, printed with 17 digits) | identical text |

`build-pixi` was then updated in place (its lock is the same as the side by side one) and rebuilt: 222 of 222,
2153 passed. The previous manifest and lock are `pixi.toml.before_cspice` and `pixi.lock.before_cspice` in
`build-pixi` and `build-gcc14`, and in git.

gcc14: 222 of 222 C++; python 2141 passed, 12 failed, all `tests/bintest/picmtch5_test.py` with
`/bin/sh: undefined symbol: rl_full_quoting_desired` (CLAUDE.md gotcha 8, the frenchpeas readline problem). There
is no earlier python run of that build to compare with, so whether these failed there before isn't known.

Not compared: large files, the Tier B and C data of the plan, osx, rifle.
