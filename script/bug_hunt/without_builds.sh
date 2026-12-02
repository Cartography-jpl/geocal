#!/bin/bash
# Step F9.3: the configure options no build directory uses, each built and
# tested in a directory of its own ($BH_WORK/without/NAME), and a build from
# a `make dist` tarball unpacked in a clean directory.
#
#   ./py.sh bash $PWD/without_builds.sh [NAME ...]     (about 15 minutes each)
#
# A line per build: configure, make all, make check (the count of failed
# suites), each ok or FAIL with the log to read. No python bindings in these
# (the option under test is in the C++ library), except "dist".
declare -A OPT=(
    [nospice]="--with-spice=no"
    [novicar]="--with-vicar-rtl=no --with-carto=no --with-afids=no"
    [nohdf5]="--with-hdf5=no --with-hdfeos5=no"
    [nohdfeos]="--with-hdfeos5=no"
    [noplugin]="--with-vicar-gdalplugin=no"
    [nobindings]=""
)
j=${BH_JOBS:-4}
# py.sh sets GDAL_PAM_ENABLED=NO (so a probe leaves no .aux.xml), but NITF
# keeps its RPC in the .aux.xml side file, so the C++ tests need PAM:
# gdal_raster_image/nitf_driver_round_trip failed in every build here
# (P16 S57). These builds write only in their own directories.
unset GDAL_PAM_ENABLED
one() {
    n=$1
    b=$BH_WORK/without/$n
    mkdir -p "$b" && cd "$b" || return
    src=$BH_REPO
    extra="--without-python-bindings ${OPT[$n]}"
    if [ "$n" = dist ]; then
        # The tarball is made in a build directory of its own (not a shared one).
        mkdir -p mk && cd mk || return
        if ! { "$BH_REPO/configure" --prefix="$b/inst" --without-documentation > configure.log 2>&1 &&
            make -j "$j" dist > dist.log 2>&1; }; then
            echo "$n: making the tarball FAILED ($b/mk/dist.log)"
            return
        fi
        t=$(ls geocal-*.tar.gz | head -1)
        cd "$b" && command rm -rf src && mkdir src && tar xzf "mk/$t" -C src --strip-components=1
        src=$b/src
        extra=""
        mkdir -p build && cd build || return
    fi
    # shellcheck disable=SC2086
    if ! "$src/configure" --prefix="$b/inst" --without-documentation $extra > configure.log 2>&1; then
        echo "$n: configure FAILED ($PWD/configure.log)"
        return
    fi
    if ! { make -j "$j" all > build.log 2>&1 && make -j "$j" geocal_test_all >> build.log 2>&1; }; then
        echo "$n: make all FAILED ($PWD/build.log): $(grep -m1 'error' build.log | cut -c1-200)"
        return
    fi
    make -j "$j" check > check.log 2>&1
    echo "$n: built; make check exit $?; $(grep -E '^# (TOTAL|PASS|SKIP|FAIL|ERROR):' check.log | tr -d '#' | tr '\n' ' ') $(grep '^FAIL: ' check.log | tr '\n' ' ' | cut -c1-300)"
}
for n in "${@:-nospice novicar nohdf5 nohdfeos noplugin nobindings dist}"; do
    for m in $n; do one "$m"; done
done
