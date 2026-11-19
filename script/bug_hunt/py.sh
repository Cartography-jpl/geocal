#!/bin/bash
# Run a command (usually python) with geocal 2.0 as installed in build-pixi.
# The current directory is $BH_CD, or the scratch directory.
. "$(dirname "${BASH_SOURCE[0]}")/env.sh"
cd "$GEOCAL_BUILD_ROOT/build-pixi" || exit 1
exec $BH_CLEAN GDAL_PAM_ENABLED=${BH_PAM:-NO} BH_VERSION=2.0 pixi run bash -c "cd ${BH_CD:-$BH_WORK/work}; \"\$@\"" bash "$@"
