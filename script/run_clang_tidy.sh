#!/bin/sh
# Run clang-tidy from the conda/pixi environment on files in the skeleton.
#
#   cd <build dir>
#   python <srcdir>/script/make_compile_commands.py
#   <srcdir>/script/run_clang_tidy.sh --checks='modernize-use-nullptr' file.cc ...
#
# The conda clang needs a little help to parse code built for the conda gcc:
#  * point it at the conda gcc (for the C++ standard library) and its sysroot.
#    clang's own builtin headers (stddef.h, the x86 intrinsics, ...) come from
#    the "clang-22" conda package (lib/clang/<version>/include); clang-tools
#    alone doesn't have them. Don't use gcc's builtin headers instead: gcc's
#    intrinsics headers call gcc-only builtins that clang rejects.
#  * blitz picks blitz/llvm/bzconfig.h for clang. The afids libblitz build 1002
#    (pinned in env/) has it; until then this script supplied a shim.
# Extra arguments are passed to clang-tidy.
set -e
: "${CONDA_PREFIX:?run inside the pixi environment}"
gccdir=$(ls -d "$CONDA_PREFIX"/lib/gcc/x86_64-conda-linux-gnu/* | tail -1)
if ! ls "$CONDA_PREFIX"/lib/clang/*/include/stddef.h > /dev/null 2>&1; then
  echo "run_clang_tidy.sh: clang's builtin headers are missing; add the \"clang-22\" package (same version as clang-tools) to the pixi env" >&2
  exit 1
fi
if ! test -e "$CONDA_PREFIX/include/blitz/llvm/bzconfig.h"; then
  echo "run_clang_tidy.sh: blitz/llvm/bzconfig.h is missing; the env needs the afids libblitz build 1002 or later (see env/)" >&2
  exit 1
fi
# --gcc-install-dir: otherwise clang may pick a newer gcc installed on the
# host for the C++ standard library headers (seen with gcc 16 on Gentoo),
# which need a newer glibc than the conda sysroot has.
exec clang-tidy -p . \
  --extra-arg=--gcc-install-dir="$gccdir" \
  --extra-arg=--sysroot="$CONDA_PREFIX/x86_64-conda-linux-gnu/sysroot" "$@"
