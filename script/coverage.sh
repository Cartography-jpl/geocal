#! /bin/bash
# Measure test coverage of geocal (Phase T, claude_notes/test_expansion_plan.md).
#
# Usage: script/coverage.sh [options] <coverage build directory>
#
# Run inside the pixi env (pixi shell, or pixi run). The build directory is
# configured here if it isn't already: -O0 --coverage, installed to
# <build dir>/inst, so it never touches the env. It is separate from the
# normal build, and large (about 11 GB).
#
# Options:
#   --no-build    Don't run configure/make/install (use what's there).
#   --cpp-only    Only run the C++ tests. Builds only geocal_test_all (no
#                 "make all", no install).
#   --python-only Only run the Python tests (keeps an earlier C++ result).
#   -j N          Parallel jobs for make and gcovr (default: number of CPUs).
#   -n N          pytest workers (default 10).
#
# COVERAGE_CONFIGURE_FLAGS in the environment adds configure options (e.g.,
# --with-msp=/path/to/msp; "make coverage" sets it from the normal build).
#
# Output, in <build dir>/coverage:
#   cpp_only.json     gcovr JSON, C++ library run by the C++ tests
#   py_cpp.json       gcovr JSON, C++ library run by the Python tests
#   combined.json     the two together
#   bindings.json     gcovr JSON for the nanobind bindings (lib/**/*_nb.cc),
#                     Python tests
#   py.json           coverage.py JSON for the geocal Python package
#   html/index.html   HTML report of combined.json
#   summary.md        the tables used in test_expansion_plan.md §3
#   uncovered/        per file uncovered line ranges (C++ tests alone), for
#                     writing tests
set -e

do_build=yes
do_cpp=yes
do_python=yes
jobs=$(nproc)
pytest_workers=10
while [ $# -gt 1 ]; do
    case "$1" in
        --no-build) do_build=no ;;
        --cpp-only) do_python=no ;;
        --python-only) do_cpp=no ;;
        -j) shift; jobs=$1 ;;
        -n) shift; pytest_workers=$1 ;;
        *) echo "Unknown option $1" >&2; exit 1 ;;
    esac
    shift
done
if [ $# -ne 1 ]; then
    sed -n '2,/^set -e/p' "$0" | sed '$d' | sed 's/^# \{0,1\}//'
    exit 1
fi
if [ -z "$CONDA_PREFIX" ]; then
    echo "Run this inside the pixi env" >&2
    exit 1
fi

# pwd -P: gcov records the physical source path, so a source directory
# reached through a symlink (e.g., /ldata/smyth/geocal-repo on rifle) must be
# resolved, or the gcovr filters below match nothing.
srcdir=$(cd "$(dirname "$0")/.." && pwd -P)
mkdir -p "$1"
builddir=$(cd "$1" && pwd)
outdir=$builddir/coverage
mkdir -p "$outdir"
gcov=$CONDA_PREFIX/bin/x86_64-conda-linux-gnu-gcov
[ -x "$gcov" ] || gcov=gcov
pyver=$(python -c 'import sys; print(f"{sys.version_info.major}.{sys.version_info.minor}")')

# Options shared by every gcovr call on the C++ library. Tests aren't
# counted.
gcovr_opts=(-j "$jobs" -r "$srcdir" "$builddir" --gcov-executable "$gcov"
            --gcov-ignore-parse-errors=all)
lib_filter=(--filter "$srcdir/(lib|cxx_python_rules/lib)/"
            --exclude '.*_test\.cc' --exclude '.*/unit_test_support\..*'
            --exclude '.*/global_fixture.*' --exclude '.*/test_all\.cc'
            --exclude '.*_nb\.cc' --exclude '.*/geocal_nb_.*')

cd "$builddir"
trap 'echo "coverage.sh failed; see the logs in $builddir and $outdir" >&2' ERR
if [ $do_build = yes ]; then
    if [ ! -e Makefile ]; then
        # conda's link flags put $CONDA_PREFIX/lib in an RPATH, so programs
        # load the env's installed libgeocal instead of this build's.
        # --enable-new-dtags makes it a RUNPATH, which LD_LIBRARY_PATH
        # overrides for the C++ tests below.
        # Run from "make coverage", make exports the normal build's CXX,
        # which configure has extended with -std=gnu++17. AFIDS_COMMON then
        # looks for a program with that whole name and fails, so strip it.
        [ -n "$CXX" ] && export CXX="${CXX%% -std=*}"
        # shellcheck disable=SC2086
        "$srcdir/configure" --prefix="$builddir/inst" --without-documentation \
            ${COVERAGE_CONFIGURE_FLAGS:-} \
            CPPFLAGS="$(echo "$CPPFLAGS" | sed 's/-O2//g')" \
            CXXFLAGS="$(echo "$CXXFLAGS" | sed 's/-O2//g') -O0 -g --coverage" \
            CFLAGS="$(echo "$CFLAGS" | sed 's/-O2//g') -O0 -g --coverage" \
            LDFLAGS="$LDFLAGS --coverage -Wl,--enable-new-dtags" > configure.out
    fi
    # The C++ tests need only geocal_test_all, so --cpp-only skips "make all"
    # and the install.
    if [ $do_python = yes ]; then
        make -j "$jobs" all > make.log 2>&1
        make install PYTHON_EDITABLE_MODE= > install.log 2>&1
    fi
    make -j "$jobs" geocal_test_all > make_test.log 2>&1
    # Remove the objects and .gcno files of sources that no longer exist
    # (e.g., a removed class). make leaves them, and gcovr reads them:
    # one compiled against an older header fails gcovr's merge ("Got
    # function ... on multiple lines"). A generated source (nb_docstrings.cc)
    # is in the build directory, not the source tree.
    find . -name '*.gcno' | while read -r f; do
        d=$(dirname "$f"); b=$(basename "$f" .gcno)
        s=${b#*-}
        if ! ls "$srcdir/${d%/.libs}/$s".c* > /dev/null 2>&1 &&
           ! ls "${d%/.libs}/$s".c* > /dev/null 2>&1; then
            rm -f "$f" "$d/$b.o" "$d/$b.lo"
        fi
    done
fi

if [ $do_cpp = yes ]; then
    echo "Running C++ tests (slow at -O0, about 20 minutes)"
    find . -name '*.gcda' -delete
    LD_LIBRARY_PATH=$builddir/.libs ./geocal_test_all > "$outdir/cpp_test.log" 2>&1 || \
        echo "Some C++ tests failed, see $outdir/cpp_test.log"
    # With --cpp-only the programs in bin/ aren't rebuilt, so their .gcno
    # files can be from older headers, which fails gcovr's merge. The C++
    # tests don't run them, so leave them out.
    cpp_exclude=()
    [ $do_python = no ] && cpp_exclude=(--exclude-directory "$builddir/bin($|/)")
    gcovr "${gcovr_opts[@]}" "${cpp_exclude[@]}" "${lib_filter[@]}" --json "$outdir/cpp_only.json"
fi

if [ $do_python = yes ]; then
    echo "Running Python tests"
    find . -name '*.gcda' -delete
    cat > "$outdir/coveragerc" <<EOF
[run]
data_file = $outdir/.coverage
source = geocal
omit = */geocal/docopt.py
patch = subprocess
EOF
    # Don't set LD_LIBRARY_PATH here: it breaks vicarb. The installed
    # _bindings.so already finds this build's libgeocal first. Unset any
    # LD_LIBRARY_PATH from the user's environment too: the RUNPATH we link
    # with puts it ahead of the env, so (on rifle) /opt/afids_support's
    # libgeotiff and libproj.so.19 got loaded next to the env's
    # libproj.so.25, and every program crashed at exit.
    (unset LD_LIBRARY_PATH
     export PATH=$builddir/inst/bin:$PATH
     export PYTHONPATH=$srcdir/python:$builddir/inst/lib/python$pyver/site-packages${PYTHONPATH:+:$PYTHONPATH}
     cd "$srcdir/python" &&
     pytest -n "$pytest_workers" -p no:cacheprovider --basetemp="$outdir/pytest_tmp" \
         --cov --cov-config="$outdir/coveragerc" \
         --cov-report=json:"$outdir/py.json" tests > "$outdir/python_test.log" 2>&1) || \
        echo "Some Python tests failed, see $outdir/python_test.log"
    if grep -q "node down" "$outdir/python_test.log"; then
        echo "WARNING: a pytest worker crashed, so the Python numbers are low"
    fi
    gcovr "${gcovr_opts[@]}" "${lib_filter[@]}" --json "$outdir/py_cpp.json"
    gcovr "${gcovr_opts[@]}" --filter "$srcdir/lib/.*_nb\.cc" --filter "$srcdir/lib/geocal_nb_.*" \
        --json "$outdir/bindings.json"
fi

if [ -e "$outdir/cpp_only.json" ] && [ -e "$outdir/py_cpp.json" ]; then
    gcovr -r "$srcdir" "${lib_filter[@]}" --add-tracefile "$outdir/cpp_only.json" \
        --add-tracefile "$outdir/py_cpp.json" --json "$outdir/combined.json"
    rm -rf "$outdir/html" && mkdir -p "$outdir/html"
    gcovr -r "$srcdir" "${lib_filter[@]}" --add-tracefile "$outdir/combined.json" \
        --html-details "$outdir/html/index.html"
fi
python "$srcdir/script/coverage_summary.py" "$srcdir" "$outdir"
echo "Summary in $outdir/summary.md"
