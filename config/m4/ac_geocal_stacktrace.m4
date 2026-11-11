#=================================================================
# std::stacktrace, used by Exception::stacktrace(). Try to link a
# program that uses it, first with nothing extra and then with
# -lstdc++exp (gcc 14 and later have it there). If one links, define
# GEOCAL_HAVE_STD_STACKTRACE (private geocal_build_config.h) and
# substitute the library as STACKTRACE_LIBS. Otherwise (libc++, so macOS
# for now) the code uses Boost.Stacktrace, which has addresses and
# exported names but no file and line. --without-std-stacktrace forces
# that, so it can be built and tested on linux.
#
# libstdc++exp.a is static and exports its __glibcxx_backtrace_*
# functions from whatever links it; two libraries built by different gcc
# versions and loaded into one python (geocal and framework) would then
# share the first copy. -Wl,--exclude-libs,libstdc++exp.a stops the
# export, when the linker accepts it. Sets geocal_stacktrace for the
# configure summary. From cxx-python-skeleton's skeleton_common.m4.
#=================================================================

AC_DEFUN([AC_GEOCAL_STACKTRACE],[
AC_ARG_WITH([std-stacktrace],
  [AS_HELP_STRING([--without-std-stacktrace],
    [use Boost.Stacktrace for Exception::stacktrace() even if std::stacktrace works])],
  [], [with_std_stacktrace=yes])
geocal_stacktrace=Boost.Stacktrace
STACKTRACE_LIBS=
if test "x$with_std_stacktrace" != xno; then
  AC_LANG_PUSH([C++])
  geocal_save_LIBS=$LIBS
  AC_MSG_CHECKING([for std::stacktrace])
  geocal_stacktrace_found=no
  for geocal_lib in "" "-lstdc++exp"; do
    LIBS="$geocal_save_LIBS $geocal_lib"
    AC_LINK_IFELSE([AC_LANG_PROGRAM([[#include <stacktrace>
#include <string>]], [[return std::to_string(std::stacktrace::current()).empty();]])],
      [geocal_stacktrace_found=yes; STACKTRACE_LIBS=$geocal_lib; break])
  done
  AC_MSG_RESULT([$geocal_stacktrace_found${STACKTRACE_LIBS:+ (with $STACKTRACE_LIBS)}])
  if test "x$geocal_stacktrace_found" = xyes; then
    geocal_stacktrace=std::stacktrace
    AC_DEFINE([GEOCAL_HAVE_STD_STACKTRACE], [1],
      [Define to 1 if Exception::stacktrace() uses std::stacktrace])
    if test "x$STACKTRACE_LIBS" = "x-lstdc++exp"; then
      AC_MSG_CHECKING([whether the linker accepts --exclude-libs for libstdc++exp.a])
      LIBS="$geocal_save_LIBS $STACKTRACE_LIBS -Wl,--exclude-libs,libstdc++exp.a"
      AC_LINK_IFELSE([AC_LANG_PROGRAM([[#include <stacktrace>
#include <string>]], [[return std::to_string(std::stacktrace::current()).empty();]])],
        [AC_MSG_RESULT([yes])
         STACKTRACE_LIBS="$STACKTRACE_LIBS -Wl,--exclude-libs,libstdc++exp.a"],
        [AC_MSG_RESULT([no])])
    fi
  fi
  LIBS=$geocal_save_LIBS
  AC_LANG_POP([C++])
fi
AC_SUBST([STACKTRACE_LIBS])
])
