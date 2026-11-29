#!/bin/bash
# The same operations run in two pixi environments, each with geocal built
# and installed in it at the same commit, and the results compared (the
# "old env against new env" step of claude_notes/third_party_testing_plan.md,
# section 4, as far as it exists).
#
#   env_compare.sh OLD NEW [OUT]
#
# OLD and NEW are build directories with their own pixi env (a name under
# $GEOCAL_BUILD_ROOT such as build-pixi, or a full path). OUT (default
# $BH_WORK/envcmp) gets the result files of each. Runs, in each env:
#   spice_numbers.py   numbers that go through CSPICE, as text
#   bin_compare.py     small runs of the python programs, their files read back
#   conform_files.py   every element type and driver written and read back
#   env_char.py        the characterization suite: PROJ conversions, VRT and
#                      gdal_translate over generated tiles, create_subset_file,
#                      gdalwarp, map and RPC metadata per driver, HDF5
# and prints SAME or the differences for each. Takes about five minutes.
. "$(dirname "${BASH_SOURCE[0]}")/env.sh"
[ $# -ge 2 ] || { sed -n '2,16p' "${BASH_SOURCE[0]}"; exit 2; }
out=${3:-$BH_WORK/envcmp}
mkdir -p "$out"
names=()
for b in "$1" "$2"; do
    case "$b" in /*) dir=$b ;; *) dir=$GEOCAL_BUILD_ROOT/$b ;; esac
    n=$(basename "$dir")
    names+=("$n")
    w=$out/work_$n
    mkdir -p "$w"
    run() {
        (cd "$dir" && $BH_CLEAN BH_WORK="$w" GDAL_PAM_ENABLED=NO BH_VERSION=2.0 timeout 1500 pixi run bash -c \
            "source \$CONDA_PREFIX/data/setup_afids_data.sh; export SPICEDATA=$BH_REPO/unit_test_data/spice; source \$CONDA_PREFIX/setup_geocal.sh; cd '$w' && $*" 2>&1 | grep -v RDRND)
    }
    run "python $BH_DIR/spice_numbers.py" > "$out/spice_$n.txt"
    run "python $BH_DIR/bin_compare.py $out/bin_$n.json" > "$out/bin_$n.log"
    run "python $BH_DIR/conform_files.py $out/files_$n.json" > "$out/files_$n.log"
    run "python $BH_DIR/env_char.py $out/char_$n.txt" > "$out/char_$n.log"
done
a=${names[0]}
b=${names[1]}
cd "$out" || exit 1
echo "== CSPICE numbers ($(wc -l < "spice_$b.txt") lines)"
diff "spice_$a.txt" "spice_$b.txt" && echo SAME
echo "== program runs"
python3 "$BH_DIR/bin_compare.py" --compare "bin_$a.json" "bin_$b.json" | tail -1
python3 "$BH_DIR/bin_compare.py" --compare "bin_$a.json" "bin_$b.json" | grep -v ": same$\|commands, " | head -40
echo "== file checks ($(tail -1 "files_$b.log"))"
cmp "files_$a.json" "files_$b.json" && diff "files_$a.log" "files_$b.log" && echo SAME
echo "== characterization suite ($(wc -l < "char_$b.txt") lines)"
python3 "$BH_DIR/env_char.py" --compare "char_$a.txt" "char_$b.txt"
