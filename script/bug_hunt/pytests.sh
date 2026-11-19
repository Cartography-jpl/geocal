#!/bin/bash
# Run the python tests against geocal as installed in build-pixi, the way
# make installcheck does, but in a changed environment and with its own
# temporary directory (so it never touches the build directory).
#
#   pytests.sh NAME [pytest arguments]
#
# The environment comes from variables given to this script:
#   BH_ENV="TZ=Asia/Kolkata PYTHONDEVMODE=1"   extra environment for pytest
#   BH_LOCALE=de_DE      build that locale (UTF-8) in $BH_WORK/locale and have
#                        every python process call setlocale(LC_ALL) with it,
#                        as an application embedding geocal might
#   BH_UNSET="HOME"      variables to remove
#   BH_TMP="dir name"    name of the temporary directory under $BH_WORK/py_NAME
#                        (to try a space or a non-ASCII character in the path)
#   BH_RUNDIR=DIR        directory to run from (default the scratch directory)
#   BH_JOBS=6            pytest-xdist processes
# Results: $BH_WORK/py_NAME/pytest.xml and log.txt; prints the summary line.
. "$(dirname "${BASH_SOURCE[0]}")/env.sh"
name=$1; shift
out=$BH_WORK/py_$name
mkdir -p "$out"
tmp="$out/${BH_TMP:-tmp}"
B=$GEOCAL_BUILD_ROOT/build-pixi
afids_data=$(sed -n 's/^AFIDS_DATA = //p' "$B/Makefile")
pre=""
if [ -n "$BH_LOCALE" ]; then
    mkdir -p "$BH_WORK/locale" "$out/site"
    [ -d "$BH_WORK/locale/$BH_LOCALE.UTF-8" ] || localedef -i "$BH_LOCALE" -f UTF-8 "$BH_WORK/locale/$BH_LOCALE.UTF-8" 2>/dev/null
    cat > "$out/site/sitecustomize.py" <<EOS
import locale
locale.setlocale(locale.LC_ALL, "$BH_LOCALE.UTF-8")
EOS
    pre="export LOCPATH=$BH_WORK/locale PYTHONPATH=$out/site:\$PYTHONPATH;"
fi
for v in $BH_UNSET; do pre="$pre unset $v;"; done
cd "$B" || exit 1
$BH_CLEAN pixi run bash -c "source $afids_data/setup_afids_data.sh && export SPICEDATA=$BH_REPO/unit_test_data/spice MARS_KERNEL=$BH_REPO/unit_test_data/mars_kernel && source $B/.pixi/envs/default/setup_geocal.sh; $pre cd '${BH_RUNDIR:-$out}' && env $BH_ENV pytest -p no:cacheprovider -n ${BH_JOBS:-6} --basetemp='$tmp' --junitxml='$out/pytest.xml' -q \"\$@\" $BH_REPO/python/tests" bash "$@" > "$out/log.txt" 2>&1
tail -1 "$out/log.txt"
