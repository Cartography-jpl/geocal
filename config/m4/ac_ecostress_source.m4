#=================================================================
# The ecostress-level1 source tree, for ecostress_archive_check
# (lib/GeoCalCore/Implementation/ecostress_archive_check.cc). That test
# reads real ECOSTRESS archives (unit_test_data/golden/ecostress), most of
# which hold ECOSTRESS classes, so it compiles those classes from the
# ECOSTRESS source. Nothing else in geocal uses ECOSTRESS, and geocal
# builds without it: the test then checks only the archives of pure geocal
# classes and reports the rest as skipped.
#
# The default looks for ecostress-level1 next to the geocal source.
# --with-ecostress-source=DIR names another place (an error if it isn't
# there), --without-ecostress-source turns it off. Call this after
# with_boost_serialization is set: the classes need serialization.
#
# Sets ecostress_source (absolute path), the Makefile conditional
# HAVE_ECOSTRESS_SOURCE and, in geocal_build_config.h,
# HAVE_ECOSTRESS_SOURCE and ECOSTRESS_SOURCE_DIR.
#=================================================================

AC_DEFUN([AC_ECOSTRESS_SOURCE],[
AC_ARG_WITH([ecostress-source],
  [AS_HELP_STRING([--with-ecostress-source@<:@=DIR@:>@],
    [ecostress-level1 source tree, for the test that reads real ECOSTRESS archives (default: ../ecostress-level1 next to the geocal source, if it is there)])],
  [], [with_ecostress_source=check])
AC_MSG_CHECKING([for the ecostress-level1 source])
have_ecostress_source=no
ecostress_source=
case "$with_ecostress_source" in
  no) geocal_ecostress_dir= ;;
  check|yes) geocal_ecostress_dir="$srcdir/../ecostress-level1" ;;
  *) geocal_ecostress_dir="$with_ecostress_source" ;;
esac
if test "x$geocal_ecostress_dir" != x; then
  if test -f "$geocal_ecostress_dir/lib/ecostress_time_table.cc"; then
    # It has to be the branch for geocal 2.0 (geocal_2.0): the master
    # branch is for geocal 1.x and doesn't compile against this one.
    # That branch qualifies the range checks, which were macros in 1.x.
    if grep "GeoCal::range_check" "$geocal_ecostress_dir/lib/ecostress_time_table.h" > /dev/null 2>&1; then
      ecostress_source=`cd "$geocal_ecostress_dir" && pwd`
      have_ecostress_source=yes
    elif test "x$with_ecostress_source" != xcheck; then
      AC_MSG_ERROR([The ecostress-level1 source in $geocal_ecostress_dir is not its geocal_2.0 branch])
    else
      AC_MSG_WARN([The ecostress-level1 source in $geocal_ecostress_dir is not its geocal_2.0 branch, not using it])
    fi
  elif test "x$with_ecostress_source" != xcheck; then
    AC_MSG_ERROR([No ecostress-level1 source in $geocal_ecostress_dir])
  fi
fi
if test "x$with_boost_serialization" != xyes; then
  have_ecostress_source=no
fi
if test "x$have_ecostress_source" = xyes; then
  AC_MSG_RESULT([$ecostress_source])
  AC_DEFINE([HAVE_ECOSTRESS_SOURCE], [1],
    [Defined if ecostress_archive_check is built with the ECOSTRESS classes])
  AC_DEFINE_UNQUOTED([ECOSTRESS_SOURCE_DIR], ["$ecostress_source"],
    [Top of the ecostress-level1 source tree])
else
  AC_MSG_RESULT([no])
fi
AC_SUBST([ecostress_source])
AM_CONDITIONAL([HAVE_ECOSTRESS_SOURCE], [test "x$have_ecostress_source" = xyes])
])
