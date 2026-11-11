#=================================================================
# Warnings for GeoCal's own code: the library and its C++ tests (not the
# generated SWIG wrappers; third-party headers are -isystem). Each flag is
# only used if the compiler takes it. Sets GEOCAL_WARN_CXXFLAGS.
#
# From cxx-python-skeleton's skeleton_common.m4, taking the skeleton's
# flags one at a time as GeoCal becomes clean for each
# (claude_documents/cpp_modernization_and_library_plan.md, Phase 1 item
# 3). The ones not here yet, with the count of warnings in GeoCal's code
# (2026-11-11): -Wsign-conversion (1280), -Wold-style-cast (713),
# -Wconversion (180; reviewed, the rest benign, see the plan). -Wno-unused-parameter: 454 unused parameters,
# mostly unnamed-in-spirit parameters of virtual functions; fixed only in
# code that is changed anyway.
#
# --enable-werror makes warnings errors; it is off by default, so a new
# compiler's new warnings don't break builds for users.
#=================================================================

AC_DEFUN([AC_GEOCAL_WARNINGS],[
AC_LANG_PUSH([C++])
GEOCAL_WARN_CXXFLAGS=""
# -Wduplicated-cond, -Wduplicated-branches and -Wlogical-op are gcc only
# (the check below drops them for clang).
for geocal_flag in -Wall -Wextra -Wno-unused-parameter -Wpedantic -Wshadow \
    -Wnon-virtual-dtor -Wduplicated-cond -Wduplicated-branches \
    -Wlogical-op -Wcast-qual -Wformat=2 -Wsuggest-override \
    -Wdeprecated-copy-dtor; do
  AX_CHECK_COMPILE_FLAG([$geocal_flag],
    [GEOCAL_WARN_CXXFLAGS="$GEOCAL_WARN_CXXFLAGS $geocal_flag"], [], [-Werror])
done
# For the test program only: Boost.Test's macros use __COUNTER__, which
# clang (>= 22) reports under -Wpedantic as a C2y extension, once per test
# case. Only for compilers that have the warning.
GEOCAL_TEST_CXXFLAGS=""
AX_CHECK_COMPILE_FLAG([-Wc2y-extensions],
  [GEOCAL_TEST_CXXFLAGS="-Wno-c2y-extensions"], [], [-Werror])
AC_SUBST([GEOCAL_TEST_CXXFLAGS])
AC_LANG_POP([C++])
AC_ARG_ENABLE([werror],
  [AS_HELP_STRING([--enable-werror], [treat compiler warnings as errors])],
  [], [enable_werror=no])
if test "x$enable_werror" = "xyes"; then
  GEOCAL_WARN_CXXFLAGS="$GEOCAL_WARN_CXXFLAGS -Werror"
fi
AC_SUBST([GEOCAL_WARN_CXXFLAGS])
])
