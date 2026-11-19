#!/bin/bash
# Run a command with the sanitizer build's geocal (build-asan/inst, ASan and
# UBSan), in the build-pixi env. A sanitizer report aborts the process.
. "$(dirname "${BASH_SOURCE[0]}")/env.sh"
A=$GEOCAL_BUILD_ROOT/build-asan
E=$GEOCAL_BUILD_ROOT/build-pixi/.pixi/envs/default
PYV=$(ls "$A/inst/lib" | grep '^python3' | head -1)
SAN=$(ls -d "$E"/lib/gcc/x86_64-conda-linux-gnu/*/ | head -1)
cd "$GEOCAL_BUILD_ROOT/build-pixi" || exit 1
exec $BH_CLEAN GDAL_PAM_ENABLED=${BH_PAM:-NO} BH_VERSION=2.0 NOLIMIT=1 pixi run bash -c "export PYTHONPATH=$A/inst/lib/$PYV/site-packages PATH=$A/inst/bin:\$PATH; export SPICEDATA=$BH_REPO/unit_test_data/spice; export UBSAN_OPTIONS=print_stacktrace=1:halt_on_error=1:suppressions=$BH_REPO/script/ubsan.supp ASAN_OPTIONS=detect_leaks=0:abort_on_error=1:allocator_may_return_null=1:max_allocation_size_mb=8000 LD_PRELOAD='${SAN}libasan.so ${SAN}libubsan.so'; cd ${BH_CD:-$BH_WORK/work}; \"\$@\"" bash "$@"
