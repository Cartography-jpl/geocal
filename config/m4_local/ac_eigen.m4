# SYNOPSIS
#
#   AC_EIGEN([required])
#
# DESCRIPTION
#
# This looks for the Eigen headers (header only, no library). We look in
# the directory given by --with-eigen=DIR (DIR/include/eigen3 or DIR
# itself), then $CONDA_PREFIX/include/eigen3, /usr/include/eigen3 and
# /usr/local/include/eigen3. geocal also needs the unsupported module
# NonLinearOptimization (the nonlinear solver), so we check for that too.
#
# If found we set EIGEN_CFLAGS, with -isystem so warnings in Eigen's own
# headers don't count against geocal (which builds warning free), define
# HAVE_EIGEN and set the Makefile conditional HAVE_EIGEN.
#
# Specify "required" to make not finding Eigen an error.

AC_DEFUN([AC_EIGEN],
[
# Guard against running twice
if test "x$done_eigen" = "x"; then
AC_HANDLE_WITH_ARG([eigen], [eigen], [Eigen], $1)
if test "x$want_eigen" = "xyes"; then
        AC_MSG_CHECKING([for Eigen headers])
        succeeded=no
        eigen_dirs=""
        if test "$ac_eigen_path" != ""; then
            eigen_dirs="$ac_eigen_path/include/eigen3 $ac_eigen_path"
        else
            if test "x$CONDA_PREFIX" != "x"; then
                eigen_dirs="$CONDA_PREFIX/include/eigen3"
            fi
            eigen_dirs="$eigen_dirs /usr/include/eigen3 /usr/local/include/eigen3"
        fi
        for d in $eigen_dirs; do
            if test -f "$d/Eigen/Core" -a -f "$d/unsupported/Eigen/NonLinearOptimization"; then
                EIGEN_CFLAGS="-isystem $d"
                succeeded=yes
                break
            fi
        done
        if test "$succeeded" = "yes"; then
            # Check that it actually compiles with our compiler and flags.
            AC_LANG_PUSH([C++])
            eigen_save_CPPFLAGS="$CPPFLAGS"
            CPPFLAGS="$CPPFLAGS $EIGEN_CFLAGS"
            AC_COMPILE_IFELSE([AC_LANG_PROGRAM([[
#include <Eigen/Dense>
#include <unsupported/Eigen/NonLinearOptimization>
]], [[Eigen::MatrixXd m(2, 2); m.setIdentity();
      Eigen::PartialPivLU<Eigen::MatrixXd> lu(m);]])],
              [], [succeeded=no])
            CPPFLAGS="$eigen_save_CPPFLAGS"
            AC_LANG_POP([C++])
        fi
        if test "$succeeded" != "yes" ; then
                AC_MSG_RESULT([no])
        else
                AC_MSG_RESULT([yes])
                AC_SUBST(EIGEN_CFLAGS)
                AC_DEFINE(HAVE_EIGEN,,[Defined if we have Eigen])
                have_eigen="yes"
        fi
fi
AM_CONDITIONAL([HAVE_EIGEN], [test "$have_eigen" = "yes"])

AC_CHECK_FOUND([eigen], [eigen],[Eigen],$1)

done_eigen="yes"
fi
])
