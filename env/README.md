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
| `newest/` | The canary: gcc 16 and the newest packages the afids packages allow. A failure here is a finding to record, not a broken tree. (Since the afids `_2` packages of 2026-11-14, the default environment solves to gcc 16, Boost 1.92 and python 3.14 too, so the canary only differs once conda-forge moves past those.) | no, on purpose |

To move the default environment to newer packages, run `make update-env PIXI_LOCKED=no`
and then, once the build and tests pass, `make update-lock`.

Create one with `make create-env ENV_NAME=gcc14` (the environment and build directory is
`../../geocal-build/build-gcc14`), and refresh the canary with `make update-env ENV_NAME=newest`
before each use. Then configure in that directory as for the default environment.

**vicar-gdalplugin 1.14 (2026-11-26).** The default and newest environments require vicar-gdalplugin 1.14 or later
(thread safe; older ones fail or give wrong pixels when GDAL 3.10+ reads a VRT over VICAR files in threads). The
1.14 package is built for Boost 1.92 only, so the gcc14 lock still has 1.13 (and there is no osx-arm64 1.14 yet).
On frenchpeas the gcc14 environment has 1.14 built from source over it (the package's rev, `485828a`):
`configure --prefix=$CONDA_PREFIX && make && make install` inside that environment, then remove
`lib/gdalplugins/gdal_vicar.{la,a}`. A `pixi install` or `make update-env ENV_NAME=gcc14` puts 1.13 back; redo the
source build after one, or build a Boost 1.84 variant of the package (`variants.yaml` `libboost`).
