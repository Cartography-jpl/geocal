#=================================================================
# Is Blitz built thread safe (--enable-threadsafe, BZ_THREADSAFE in its
# bzconfig.h)? Without it the reference count of the memory a
# blitz::Array shares isn't atomic, so classes that copy Blitz arrays
# can't be used from several threads at once (ThreadPool users such as
# the Resampler do). A warning, not an error: single threaded code works
# either way. Sets geocal_blitz_threadsafe (yes/no) for the configure
# summary. Call after AC_BLITZ. From cxx-python-skeleton's
# SKELETON_BLITZ_THREADSAFE (its third review T7.4).
#=================================================================

AC_DEFUN([AC_BLITZ_THREADSAFE],[
AC_LANG_PUSH([C++])
geocal_save_CPPFLAGS="$CPPFLAGS"
CPPFLAGS="$CPPFLAGS $BLITZ_CFLAGS"
AC_MSG_CHECKING([whether Blitz is thread safe])
AC_COMPILE_IFELSE([AC_LANG_PROGRAM([[#include <blitz/blitz.h>
#ifndef BZ_THREADSAFE
#error Blitz was built without --enable-threadsafe
#endif]], [])],
  [geocal_blitz_threadsafe=yes], [geocal_blitz_threadsafe=no])
AC_MSG_RESULT([$geocal_blitz_threadsafe])
CPPFLAGS="$geocal_save_CPPFLAGS"
AC_LANG_POP([C++])
if test "$geocal_blitz_threadsafe" != yes; then
  AC_MSG_WARN([Blitz isn't thread safe (BZ_THREADSAFE not defined): classes that copy Blitz arrays can't be used from several threads at once. In geocal every object's thread_safety() is then NOT_THREAD_SAFE, so parallel calls run serially, and the unit tests that expect THREAD_SAFE fail])
fi
])
