# configure finds things outside the conda build environment (2026-11-28)

Found while building the geocal conda packages in
`/ldata/smyth/afids-conda-package` (recipes `geocal/` for 1.x, built from
master, and `geocal-2/` for develop_2_0). Notes there:
`claude_notes/linux-build.md` and `claude_notes/osx-build.md`.

That recipe works around these for now, so nothing is urgent. The fixes
belong in geocal's m4 files, so future builds don't depend on the
workarounds. Each problem below is in both master and develop_2_0, with
small differences between the branches.

## Background: the conda build environment

conda-build and rattler-build both set `CONDA_BUILD=1`. The libraries being
built against are in the host env, `$PREFIX`. `CONDA_PREFIX` is set too, but
by rattler-build to the *build* env (compilers and tools), not to `$PREFIX`.
So a check that looks in `$CONDA_PREFIX` doesn't find the host libraries
during a package build. It works in a normal activated environment, where
`CONDA_PREFIX` is the environment geocal is built into.

The machines these packages are built on (rifle, the mac) also have
`/opt/afids_support`, MacPorts (`/opt/local`) and other installs. Anything
configure finds there ends up in the package, e.g. in `geocal.pc`.

## 1. `afids_common.m4` always adds `/opt/afids_support/lib/pkgconfig`

`pkg_extra_path` always ends with `/opt/afids_support/lib/pkgconfig`. When a
library isn't found in the conda env, pkg-config quietly finds the
`/opt/afids_support` copy. This happened for hdfeos5 (item 2): the published
linux geocal 1.x package had `-L/opt/afids_support/lib
-R/opt/afids_support/lib` in `geocal.pc`.

Suggested fix: when `CONDA_BUILD` is set, use `$PREFIX/lib/pkgconfig` and
leave out `/opt/afids_support` (and `$THIRDPARTY`). Outside a conda build,
the current behavior is fine.

## 2. hdfeos5: the conda special case, and static libraries

`ac_hdfeos5.m4` has a special case for conda (there is no pkg-config file for
hdfeos5), but it looks in `$CONDA_PREFIX`, which in a package build is the
build env (see above). It then falls through to `AC_SEARCH_LIB`.

conda-forge's hdfeos5 has only static libraries, on linux and osx
(`libhe5_hdfeos.a`, `libGctp.a`). `AC_SEARCH_LIB` (`ac_search_lib.m4`) only
accepts `.so` or `.dylib`, so it skips the conda copy and goes on through
`/opt/afids_support /opt/afids /usr /usr/local /opt /opt/local
/opt/local/lib/hdfeos5 /sw`. On the mac it found MacPorts' hdfeos5; on linux,
pkg-config found `/opt/afids_support`'s (item 1).

Recipe workaround now: configure is run with `CONDA_PREFIX="$PREFIX"`.

Suggested fixes:
- In the special case, check `$PREFIX` when `CONDA_BUILD` is set.
- Have `AC_SEARCH_LIB` accept `.a` as well.
- When `CONDA_BUILD` is set, search only `$PREFIX` in `AC_SEARCH_LIB`. The
  same list of system directories is in `ac_vicar_gdalplugin.m4`, and
  `ac_boost.m4` searches `/opt/afids_support` too.

## 3. hdf5: pkg-config gives only the C library

`AC_HDF5` (`ac_hdf5.m4`) first tries `PKG_CHECK_MODULES([HDF5], [hdf5])`.
conda's `hdf5.pc` has just `-lhdf5`, the C library. geocal uses the HDF5 C++
API (`lib/GeoCalCore/Support/hdf_file.h`), so `libgeocal` was linked without
`libhdf5_cpp`, had unresolved `H5::` symbols, and `import geocal` failed on
the mac. On linux it probably only worked because something else loaded
`libhdf5_cpp`. The search fallback asks for `-lhdf5_cpp -lhdf5_hl -lhdf5`,
but isn't reached when pkg-config succeeds.

Recipe workaround now: configure gets
`HDF5_LIBS="-L$PREFIX/lib -lhdf5_cpp -lhdf5_hl -lhdf5"`, and the recipe tests
`python -c "import geocal"`.

Suggested fix: ask pkg-config for the C++ library too. conda installs
`hdf5_cpp.pc` and `hdf5_hl.pc` (check what they contain and require). Or add
`-lhdf5_cpp -lhdf5_hl` to what the `hdf5` module gives.

## Minor

- With `--without-documentation`, configure still finds a doxygen (here
  `/usr/bin/doxygen`). It isn't used, so this is harmless.
- `/opt/afids/data/isisdata` is the `--with-isis-data` default in
  `configure.ac`, so it is in every package's setup scripts. It isn't
  something found on the build machine. Fine as it is, unless conda users
  should get a different default.

## Checking a fix

In `/ldata/smyth/afids-conda-package`:
1. Remove the workarounds from the recipe: `CONDA_PREFIX="$PREFIX"` and
   `HDF5_LIBS=...` in `geocal/recipe.yaml`. `geocal-2/recipe.yaml` doesn't
   have them yet, and needs them if develop_2_0 isn't fixed first.
2. Build with `--keep-build`, then run `claude_notes/leak-scan.sh` (see
   `claude_notes/linux-build.md` there).
3. `lib/pkgconfig/geocal.pc` in the package should mention only the build
   prefix. `import geocal` should work, and `libgeocal.so` should have
   `libhdf5_cpp` in its NEEDED entries.
