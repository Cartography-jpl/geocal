This is a small amount of support for creating a pixi environment for development. 
We have this separate, because this is needed *before* we can do the normal configure/make
for the rest of the system (e.g., we don't have the compilers installed yet).

This repository doesn't require using pixi/conda, you just need to have the various 
requirements installed. But pixi is a simple way to handle this, so it is what we
usually do.

The pixi environment has a simple "configure" task that can be used after the environment
is created. This is just a convenience, you can also just directly run configure.

There is a small Makefile to handle creating this environment. You can create a 
Makefile.local file to override any of the Makefile content.

Note if you aren't a JPL developer, you can use the released versions of these
environments, see [afids conda package](https://github.com/Cartography-jpl/afids-conda-package).

You should already have [pixi installed](https://pixi.sh/latest/#installation), the makefile
assumes this is available.

## Other environments

`linux/` (and `osx/`) is the default development environment. The others are for
regular check builds (see Phase 0 of `claude_notes/cpp_modernization_and_library_plan.md`).
Each is the default manifest with the changes marked `CHANGED` in its `pixi.toml`; if you
change `linux/pixi.toml`, carry the change over.

| Directory | Purpose | Locked |
|---|---|---|
| `gcc14/` | The minimums: gcc 14, Boost 1.84, python 3.13 | yes |
| `abi3/` | Only python 3.13, the oldest python geocal supports: its headers, for the stable ABI wheel (`--with-python-stable-abi`; README.md, "The wheel"). Raise it with `requires-python` | yes |
| `newest/` | The canary: gcc 16 and the newest packages the afids packages allow. A failure here is a finding to record, not a broken tree. (Since the afids `_2` packages of 2026-11-14, the default environment solves to gcc 16, Boost 1.92 and python 3.14 too, so the canary only differs once conda-forge moves past those.) | no, on purpose |

To move the default environment to newer packages, run `make update-env PIXI_LOCKED=no`
and then, once the build and tests pass, `make update-lock`.

Create one with `make create-env ENV_NAME=gcc14` (the environment and build directory is
`../../geocal-build/build-gcc14`), and refresh the canary with `make update-env ENV_NAME=newest`
before each use. Then configure in that directory as for the default environment.

**vicar-gdalplugin 1.14 (2026-11-26, rebuilt 2026-11-28).** The default, newest and gcc14 environments require
vicar-gdalplugin 1.14 or later (thread safe; older ones fail or give wrong pixels when GDAL 3.10+ reads a VRT over
several VICAR files in threads). Since build 2 (2026-11-28) the plugin no longer uses Boost. The afids channel still
has two builds of it, because a GDAL plugin is built for one GDAL minor version: the usual one (GDAL 3.13) and one
for the gcc14 environment (GDAL 3.11; afids-conda-package's `variants_gcc14.yaml`,
`make build-vicar-gdalplugin-gcc14`, used only to test geocal against the older compiler). The gcc14 environment
can't move to GDAL 3.13: conda-forge's Boost 1.84 needs icu 75 and GDAL 3.13 a newer icu. There is no osx-arm64
1.14 yet.

**CSPICE from conda-forge (2026-11-28).** The environments take `cspice` from conda-forge; the afids channel's own
`spice` package is no longer used (the afids packages of 2026-11-28 depend on `cspice`). The conda-forge package
has a shared `libcspice.so` and its headers in `include/cspice`, which `configure` looks for (`config/m4/ac_spice.m4`)
beside the old place, `include`. `osx/pixi.toml` names `cspice` and `vicar-gdalplugin >=1.14` too (2026-11-29), but
its `pixi.lock` is the old one (afids `spice`, plugin 1.13): it can only be solved again on a Mac, once the osx afids
packages are rebuilt against `cspice` and there is an osx-arm64 plugin 1.14.

**afids packages without `/opt` leaks (2026-11-29).** afids `_6`, afids-carto and afids-xvd `_4`, vicar, vicar-rtl
and vicar-gdalplugin one build later, itcl `_6`, tix `_7`, libblitz `_1003` (pinned in `pixi.toml`): the same
sources, rebuilt so that nothing from the build machine's `/opt/afids*` or system directories gets in. No change in
geocal's results (`claude_notes/env_update_2026_11_29_afids_leaks.md`). A side by side env made by hand (copying
`pixi.toml`) needs `pixi config set --local run-post-link-scripts insecure` too, as `create-env` does: without it
afids-data's post-link script doesn't run and `$SPICEDATA/geocal.ker` keeps the package's build path.
