#=================================================================
# Checking options for GeoCal's own builds (Phase 0 step 4 of
# claude_documents/cpp_modernization_and_library_plan.md, from
# cxx-python-skeleton's config/m4_local/skeleton_common.m4). Call after
# AFIDS_COMMON, which runs AC_ENABLE_DEBUG.
#
# * A debug build (--enable-debug) also turns on libstdc++'s assertions
#   (-D_GLIBCXX_ASSERTIONS: bounds checks in std::vector, std::array,
#   std::string and other precondition checks). It doesn't change the
#   ABI, so code built with and without it can be mixed. Substituted as
#   GEOCAL_DEBUG_CPPFLAGS, which common.am adds to AM_CPPFLAGS.
#
# * --enable-sanitizers builds everything with AddressSanitizer and
#   UndefinedBehaviorSanitizer, --enable-sanitizers=LIST with the ones in
#   LIST (e.g. address, or undefined). The flags are added here, after
#   AC_ENABLE_DEBUG has set CXXFLAGS, so a debug build keeps them. "make
#   check" then sets the sanitizer options (common.am) and, for the python
#   tests, preloads the sanitizer runtimes: libtool links shared libraries
#   with -nostdlib, so libgeocal and the extension modules don't pull them
#   in, and python itself isn't built with them. In a conda environment,
#   configure in one with conda's compiler activation (pixi run): without
#   it the sanitizer runtime can link against the host's libraries.
#=================================================================

AC_DEFUN([GEOCAL_CHECK_OPTIONS],[
GEOCAL_DEBUG_CPPFLAGS=
if test "x$enable_debug" = "xyes"; then
   GEOCAL_DEBUG_CPPFLAGS=-D_GLIBCXX_ASSERTIONS
fi
AC_SUBST([GEOCAL_DEBUG_CPPFLAGS])

AC_ARG_ENABLE([sanitizers],
  [AS_HELP_STRING([--enable-sanitizers@<:@=LIST@:>@],
    [build with the sanitizers in LIST, comma separated (default: address,undefined)])],
  [], [enable_sanitizers=no])
case "$enable_sanitizers" in
  no) geocal_sanitizers= ;;
  yes) geocal_sanitizers=address,undefined ;;
  *) geocal_sanitizers=$enable_sanitizers ;;
esac
GEOCAL_SANITIZER_PRELOAD=
if test -n "$geocal_sanitizers"; then
  # UBSan's vptr check together with Blitz's bounds checks (-DBZ_DEBUG,
  # from --enable-debug) makes gcc 15 take over half an hour on the Blitz
  # serialization code (the skeleton's measurement). Keep the vptr check,
  # which covers the casts in the GenericObject hierarchy, and leave out
  # the Blitz checks: a debug build without sanitizers has them, and ASan
  # finds most out of bounds accesses.
  case ",$geocal_sanitizers," in
    *,undefined,*|*,vptr,*)
      case " $CXXFLAGS $CPPFLAGS " in
        *" -DBZ_DEBUG "*)
          CXXFLAGS=`echo " $CXXFLAGS " | sed -e 's/ -DBZ_DEBUG / /g' -e 's/^ //' -e 's/ $//'`
          CPPFLAGS=`echo " $CPPFLAGS " | sed -e 's/ -DBZ_DEBUG / /g' -e 's/^ //' -e 's/ $//'`
          AC_MSG_NOTICE([no Blitz bounds checks (-DBZ_DEBUG) with the undefined sanitizer: gcc is too slow with both]) ;;
      esac ;;
  esac
  geocal_san_flags="-fsanitize=$geocal_sanitizers -fno-omit-frame-pointer"
  CXXFLAGS="$CXXFLAGS $geocal_san_flags"
  CFLAGS="$CFLAGS $geocal_san_flags"
  LDFLAGS="$LDFLAGS $geocal_san_flags"
  AC_LANG_PUSH([C++])
  AC_MSG_CHECKING([whether $CXX builds with $geocal_san_flags])
  AC_LINK_IFELSE([AC_LANG_PROGRAM([], [])], [AC_MSG_RESULT([yes])],
    [AC_MSG_RESULT([no])
     AC_MSG_ERROR([$CXX can't build with $geocal_san_flags])])
  AC_LANG_POP([C++])
  for geocal_san in address:asan undefined:ubsan; do
    case ",$geocal_sanitizers," in
      *,${geocal_san%%:*},*)
        GEOCAL_SANITIZER_PRELOAD="$GEOCAL_SANITIZER_PRELOAD `$CXX -print-file-name=lib${geocal_san##*:}.so`" ;;
    esac
  done
fi
AC_SUBST([GEOCAL_SANITIZER_PRELOAD])
AM_CONDITIONAL([GEOCAL_SANITIZERS], [test -n "$geocal_sanitizers"])
])
