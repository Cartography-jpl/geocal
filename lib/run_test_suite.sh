#!/bin/sh
# Runs one top-level Boost test suite of geocal_test_all. This is the
# LOG_COMPILER for the cxx_test/<suite>.cxxtest entries of TESTS
# (lib/test_suites.am), so automake's parallel harness runs the suites in
# parallel: make -jN check. The argument is the (empty) stamp file; the
# suite is its base name. Each test case runs in its own directory,
# test_runs/<suite>/<case>/ (GlobalFixture).
#
#   make check TESTS=cxx_test/rsm_grid.cxxtest   runs one suite
#   make recheck                                 reruns the failures
#
# lib/test_all.sh (make geocal-check) runs the whole program at once.

# No file name globbing: the filters can contain "*".
set -f
suite=$(basename "$1" .cxxtest)

# One BLAS/OpenMP thread per process unless the caller set them: with
# several suites running at once, more threads only oversubscribe the
# machine (OpenBLAS's threads don't speed up any test).
OPENBLAS_NUM_THREADS=${OPENBLAS_NUM_THREADS:-1}
OMP_NUM_THREADS=${OMP_NUM_THREADS:-1}
export OPENBLAS_NUM_THREADS OMP_NUM_THREADS

# Naming a suite in --run_test also runs its test cases marked disabled(),
# so exclude those (GEOCAL_TEST_DISABLED, from lib/test_suites.am).
exclude=""
for t in $GEOCAL_TEST_DISABLED; do
    case $t in
        "$suite"/*) exclude="$exclude --run_test=!$t" ;;
    esac
done

exec ./geocal_test_all --run_test="$suite" $exclude
