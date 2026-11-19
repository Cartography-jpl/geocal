#!/bin/bash
# Run the C++ test suites of a build under a harder condition, each suite in
# its own process and directory, outside the build directory.
#
#   cxx_suites.sh MODE [suite ...]
#
# MODE: plain     as make check runs them (to see the harness itself works)
#       valgrind  memcheck: use of uninitialized values, invalid reads
#       vgleak    valgrind's leak check only: memory definitely lost
#       fptrap    floating point traps on (fptrap.c): SIGFPE where a NaN is made
#       random    the test cases of each suite in random order (BH_SEED, default 1)
#       leak      the sanitizer's leak check; BH_BUILD must be a sanitizer build
#                 whose geocal_test_all is up to date
# BH_BUILD: the build directory (default build-pixi). BH_JOBS: processes (default 6).
# Results: $BH_WORK/cxx_MODE/<suite>.log, and a line per suite on stdout:
# ok, or FAIL with the exit status (139 = SIGSEGV, 136 = SIGFPE, 134 = abort).
. "$(dirname "${BASH_SOURCE[0]}")/env.sh"
mode=$1; shift
build=${BH_BUILD:-$GEOCAL_BUILD_ROOT/build-pixi}
out=$BH_WORK/cxx_$mode${BH_TAG:+_$BH_TAG}
mkdir -p "$out"
if [ $# -gt 0 ]; then
    suites="$*"
else
    suites=$(sed -n 's|.*cxx_test/\(.*\)\.cxxtest.*|\1|p' "$BH_REPO/lib/test_suites.am")
fi
pre=""; args=""; envs=""
case $mode in
    plain) ;;
    valgrind)
        pre="valgrind -q --error-exitcode=99 --track-origins=yes --max-stackframe=5000000 --suppressions=$BH_REPO/config/valgrind.suppressions" ;;
    vgleak)
        pre="valgrind -q --error-exitcode=99 --leak-check=full --show-leak-kinds=definite --errors-for-leak-kinds=definite --undef-value-errors=no --max-stackframe=5000000 --suppressions=$BH_REPO/config/valgrind.suppressions" ;;
    fptrap)
        cd "$GEOCAL_BUILD_ROOT/build-pixi" && $BH_CLEAN pixi run bash -c "\$CC -shared -fPIC -O2 -o $BH_WORK/fptrap.so $BH_DIR/fptrap.c -lm -ldl" || exit 1
        envs="LD_PRELOAD=$BH_WORK/fptrap.so BH_FPTRAP=${BH_FPTRAP:-izo}" ;;
    random) args="--random=${BH_SEED:-1}" ;;
    leak)
        E=$GEOCAL_BUILD_ROOT/build-pixi/.pixi/envs/default
        envs="ASAN_OPTIONS=detect_leaks=1 LSAN_OPTIONS=suppressions=$BH_REPO/script/lsan.supp UBSAN_OPTIONS=print_stacktrace=1:suppressions=$BH_REPO/script/ubsan.supp" ;;
    *) echo "unknown mode $mode"; exit 1 ;;
esac
cat > "$out/one.sh" <<EOS
#!/bin/bash
s=\$1
d=$out/run/\$s
mkdir -p \$d && cd \$d || exit 1
export OPENBLAS_NUM_THREADS=1 OMP_NUM_THREADS=1
env $envs $pre $build/geocal_test_all --run_test=\$s $args > $out/\$s.log 2>&1
rc=\$?
if [ \$rc -eq 0 ]; then echo "ok \$s"; else echo "FAIL \$s \$rc"; fi
EOS
chmod +x "$out/one.sh"
cd "$GEOCAL_BUILD_ROOT/build-pixi" || exit 1
echo $suites | tr ' ' '\n' | $BH_CLEAN pixi run /usr/bin/xargs -P "${BH_JOBS:-6}" -n 1 "$out/one.sh"
