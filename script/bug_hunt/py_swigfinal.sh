#!/bin/bash
# Like py.sh, but the last SWIG state of 2.0 (tag swig-final) as installed in build-swig-final (rifle only; it is not
# 1.28). Programs: BH_BIN=$GEOCAL_BUILD_ROOT/swig-final-src/python/bin.
export BH_WORK=${BH_WORK_SWIGFINAL:-${GEOCAL_BUILD_ROOT:-/ldata/smyth/geocal-build}/bug_hunt_swigfinal}
mkdir -p "$BH_WORK/work"
. "$(dirname "${BASH_SOURCE[0]}")/env.sh"
M="$GEOCAL_BUILD_ROOT/build-swig-final/inst"
cd "$GEOCAL_BUILD_ROOT/build-pixi" || exit 1
exec $BH_CLEAN GDAL_PAM_ENABLED=${BH_PAM:-NO} BH_VERSION=swigfinal BH_BIN=${BH_BIN:-$GEOCAL_BUILD_ROOT/swig-final-src/python/bin} pixi run bash -c "cd ${BH_CD:-$BH_WORK/work}; PYTHONPATH=$M/lib/python3.14/site-packages LD_PRELOAD=$M/lib/libgeocal.so.0 \"\$@\"" bash "$@"
