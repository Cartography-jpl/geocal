# SYNOPSIS
#
#   AC_SPICE([required])
#
# DESCRIPTION
#
# This looks for the SPICE library. If we find it, then we set the
# Makefile conditional HAVE_SPICE. We also set SPICE_CFLAGS and
# SPICE_LIBS
#
# Not finding this library might or might not indicate an error. If you
# want an error to occur if we don't find the library, then specify
# "required". Otherwise, leave it as empty and we'll just silently
# return if we don't find the library.

AC_DEFUN([AC_SPICE],
[
# Guard against running twice
if test "x$done_spice" = "x"; then
AC_HANDLE_WITH_ARG([spice], [spice], [SPICE], $1)

if test "x$want_spice" = "xyes"; then
        AC_MSG_CHECKING([for SPICE library])
        succeeded=no
        # The conda-forge cspice package has its headers in include/cspice,
        # a SPICE toolkit installed by hand (or the old afids spice package)
        # has them in include. -isystem: CSPICE's headers have old-style
        # casts, which our warning flags would otherwise report.
        if test "$ac_spice_path" != ""; then
            SPICE_LIBS="-Wl,-rpath,$ac_spice_path/lib -L$ac_spice_path/lib -lcspice"
            if test -e "$ac_spice_path/include/cspice/SpiceCK.h"; then
                SPICE_CFLAGS="-isystem $ac_spice_path/include/cspice"
            else
                SPICE_CFLAGS="-isystem $ac_spice_path/include"
            fi
            succeeded=yes
        else
            # The conda environment we build against (AFIDS_SEARCH_DIRS:
            # $PREFIX in a conda package build), then $prefix.
            AFIDS_SEARCH_DIRS
            for ac_spice_dir in "$afids_conda_prefix" "$prefix"; do
                if test "x$ac_spice_dir" != x && test "$succeeded" != "yes"; then
                    if test -e "$ac_spice_dir/include/SpiceCK.h"; then
                        SPICE_LIBS="-Wl,-rpath,$ac_spice_dir/lib -L$ac_spice_dir/lib -lcspice"
                        SPICE_CFLAGS="-isystem $ac_spice_dir/include"
                        succeeded=yes
                    elif test -e "$ac_spice_dir/include/cspice/SpiceCK.h"; then
                        SPICE_LIBS="-Wl,-rpath,$ac_spice_dir/lib -L$ac_spice_dir/lib -lcspice"
                        SPICE_CFLAGS="-isystem $ac_spice_dir/include/cspice"
                        succeeded=yes
                    fi
                fi
            done
            if test "$succeeded" != "yes" ; then
	        AC_SEARCH_LIB([SPICE], [spice], , [SpiceCK.h], ,
                            [libcspice], [-lcspice])
            fi
            # The conda-forge layout (include/cspice) anywhere in the
            # AFIDS_SEARCH_DIRS directories.
            if test "$succeeded" != "yes" ; then
	        AC_SEARCH_LIB([SPICE], [spice], [cspice/], [SpiceCK.h], ,
                              [libcspice], [-lcspice])
            fi
            # AC_SEARCH_LIB gives -I; we want -isystem (see above). But not
            # for /usr/include or /usr/local/include, which the compiler
            # searches anyway: -isystem there reorders the system include
            # directories, which breaks libstdc++'s #include_next.
            SPICE_CFLAGS=`echo " $SPICE_CFLAGS " | sed 's| -I/usr/include/* | |g; s| -I/usr/local/include/* | |g; s| -I| -isystem |g; s|^ *||; s| *$||'`
        fi

        if test "$succeeded" != "yes" ; then
                AC_MSG_RESULT([no])
        else
                AC_MSG_RESULT([yes])
                AC_SUBST(SPICE_CFLAGS)
                AC_SUBST(SPICE_LIBS)
                have_spice="yes"
                AC_DEFINE(HAVE_SPICE,,[Defined if we have SPICE])
        fi
fi
AM_CONDITIONAL([HAVE_SPICE], [test "$have_spice" = "yes"])

AC_CHECK_FOUND([spice], [spice],[SPICE],$1)
done_spice="yes"
fi
])
