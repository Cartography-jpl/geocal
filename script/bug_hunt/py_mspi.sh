#!/bin/bash
# Like py.sh, but geocal 2.0 as installed in build-mspi-shared (the AirMSPI classes; rifle only).
# Results and the factory index go to $GEOCAL_BUILD_ROOT/bug_hunt_mspi, so they don't mix with py.sh's.
export BH_WORK=${BH_WORK_MSPI:-${GEOCAL_BUILD_ROOT:-/ldata/smyth/geocal-build}/bug_hunt_mspi}
mkdir -p "$BH_WORK/work"
. "$(dirname "${BASH_SOURCE[0]}")/env.sh"
M="$GEOCAL_BUILD_ROOT/build-mspi-shared/inst"
cd "$GEOCAL_BUILD_ROOT/build-pixi" || exit 1
exec $BH_CLEAN GDAL_PAM_ENABLED=${BH_PAM:-NO} BH_VERSION=2.0 pixi run bash -c "cd ${BH_CD:-$BH_WORK/work}; PYTHONPATH=$M/lib/python3.14/site-packages LD_PRELOAD=$M/lib/libgeocal.so.0 \"\$@\"" bash "$@"
