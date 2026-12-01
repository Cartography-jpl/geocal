# Building MSPI-Shared and `build-mspi-shared` on frenchpeas

First done 2026-12-01 by the P15 sub-agent (Phase 11, findings 137 to 139). Before that, the AirMSPI classes
(`lib/Mspi`, `--with-mspi-shared`) were only compiled on rifle.

## Current state

* MSPI-Shared is cloned from `/data2/smythdata/MSPI-Shared` at `4044c46` and installed under the session
  scratchpad: `/tmp/claude-1000/-data2-smythdata-geocal-repo/67a75a0a-c176-4d9a-b256-c2e4957fefe7/scratchpad/p15a/`
  (`mspi_src/`, `mspi_install/`, 61 MB). **`/tmp` can be cleaned.** If it is, rebuild as below. A persistent prefix
  would be better, for example `/data2/smythdata/geocal-build/mspi-shared-install`. geocal's build links to the
  prefix, so after moving it, configure `build-mspi-shared` again.
* `/data2/smythdata/geocal-build/build-mspi-shared` is configured with
  `--prefix=$B/inst --with-mspi-shared=<mspi prefix> --without-documentation`. It installs into its own `inst/`,
  like rifle's, and stays out of `build-pixi`'s way.

## MSPI-Shared

Use the `build-pixi` env, through `pixi shell-hook` output sourced in a script. Four changes are needed:

* Delete `Support/src/simplify_polygon.{cc,h}` and its test: the env has no geos C++ headers. geocal doesn't
  use it.
* `HE5_HdfEosDef.h` forces `H5_USE_16_API`, so pass `-DH5<func>_vers=2` for each versioned HDF5 call (list below).
* Use `build-pixi`'s `libtool`: the env's has afids build paths in it.
* Drop `-lboost_system` and `-logdi` from the libraries.

```bash
E=/data2/smythdata/geocal-build/build-pixi/.pixi/envs/default
P=<mspi prefix>
cd <clone>/MSPI-Shared
export PATH=$E/bin:$PATH
H5V="-DH5Acreate_vers=2 -DH5Aiterate_vers=2 -DH5Dcreate_vers=2 -DH5Dopen_vers=2 -DH5Eclear_vers=2 \
 -DH5Eprint_vers=2 -DH5Epush_vers=2 -DH5Eset_auto_vers=2 -DH5Eget_auto_vers=2 -DH5Ewalk_vers=2 -DH5Gcreate_vers=2 \
 -DH5Gopen_vers=2 -DH5Pget_filter_vers=2 -DH5Pget_filter_by_id_vers=2 -DH5Pinsert_vers=2 -DH5Pregister_vers=2 \
 -DH5Rget_obj_type_vers=2 -DH5Tarray_create_vers=2 -DH5Tcommit_vers=2 -DH5Tget_array_dims_vers=2 -DH5Topen_vers=2 \
 -DH5Rdereference_vers=2 -DH5Fget_info_vers=2 -DH5Oget_info_vers=2 -DH5Oget_info_by_name_vers=2 \
 -DH5Literate_vers=2 -DH5Lvisit_vers=2"
ARGS=(LIBTOOL=/data2/smythdata/geocal-build/build-pixi/libtool prefix=$P HDFBASE=$E BOOSTBASE=$E TOOLSDIR=$E
  HDFEOS2INC=$E/include HDFEOS5INC=$E/include HDF4INC=$E/include HDF5INC=$E/include
  HDF4LIB=$E/lib HDFEOS2LIB=$E/lib HDFEOS5LIB=$E/lib HDF5LIB=$E/lib
  OTHERLIBS="-L$E/lib -lboost_regex -lboost_filesystem -lboost_date_time -lgdal -lgeos -lm"
  CXX="$E/bin/x86_64-conda-linux-gnu-c++ -std=c++17 -fPIC $H5V" CC="$E/bin/x86_64-conda-linux-gnu-cc -fPIC"
  OPTFLAG=-O2)
make -j 12 "${ARGS[@]}"
make "${ARGS[@]}" install
```

## geocal

```bash
B=/data2/smythdata/geocal-build/build-mspi-shared
mkdir -p $B && cd $B
/data2/smythdata/geocal-repo/configure --prefix=$B/inst --with-mspi-shared=$P --without-documentation
LD_PRELOAD=$B/.libs/libgeocal.so.0 make -j 12 all
make -j 12 geocal_test_all
make -j 12 check
```

`make all` needs the `LD_PRELOAD`. Without it, the stub generation step loads the env's installed `libgeocal`
(built without MSPI-Shared), because the RPATH comes before `LD_LIBRARY_PATH`. The python tests also need the
preload, as on rifle (see CLAUDE.md). With the preload, 23 subprocess tests fail on frenchpeas (rsync, vicarb,
`/bin/sh`, the task pipelines). Rifle has 3 such failures. They are the known preload problem; run those tests in
`build-pixi`.

At `e418137ee`: C++ `make check` passed 225 of 225, including every MSPI suite. Python with the preload: 2509 passed,
23 failed (all of them the preload subprocess failures), 273 skipped, 2 xfailed.
