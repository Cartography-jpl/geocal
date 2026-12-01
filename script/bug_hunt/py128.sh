#!/bin/bash
# Run python with the geocal 1.28 (SWIG) install. Arguments go to python.
. "$(dirname "${BASH_SOURCE[0]}")/env.sh"
# The table of constructor calls as it was at the last SWIG commit: the one
# in the tree now uses what only the nanobind bindings can do.
T=$BH_WORK/table_swig_final
if [ ! -f "$T/swig_smoke_table.py" ]; then
    mkdir -p "$T"
    for f in swig_smoke_table.py swig_smoke_infra.py; do
        git -C "$BH_REPO" show "swig-final:python/tests/$f" > "$T/$f"
    done
fi
PYV=$(ls "$GEOCAL_128_INSTALL/lib" | grep '^python3' | head -1)
cd "$GEOCAL_128_ENV" || exit 1
exec $BH_CLEAN GDAL_PAM_ENABLED=${BH_PAM:-NO} BH_VERSION=1.28 BH_TABLE_128=$T BH_TESTS_128=$GEOCAL_128_SRC/python/tests pixi run bash -c "cd ${BH_CD:-$BH_WORK/work}; export SPICEDATA=$BH_REPO/unit_test_data/spice; PYTHONPATH=$GEOCAL_128_INSTALL/lib/$PYV/site-packages:$GEOCAL_128_SRC/python LD_LIBRARY_PATH=$GEOCAL_128_INSTALL/lib:\$CONDA_PREFIX/lib python \"\$@\"" bash "$@"
