#!/bin/sh
# make check test: lib/test_suites.am lists every top-level suite of
# geocal_test_all and its disabled test cases, so a new suite can't
# silently go unrun. "make update-test-suites" updates the list.
exec ${PYTHON:-python3} "$srcdir/script/test_suites.py" check \
     --program ./geocal_test_all --am "$srcdir/lib/test_suites.am"
