#!/bin/bash
# Step F7.2: a build of the C++ library for libFuzzer (clang 22, coverage
# instrumentation, ASan and UBSan), in $BH_WORK/fuzz/build, and the fuzz
# program fuzz_target.cc linked against it. No python bindings. The compiler
# setup is build-clang's (clang with conda gcc's libstdc++, wrapper scripts
# so CC and CXX are single words).
#
#   ./py.sh bash $PWD/fuzz_build.sh        (about 25 minutes the first time)
#
# Run it through py.sh: it needs build-pixi's environment.
set -e
src=$BH_REPO
b=$BH_WORK/fuzz/build
san="-fsanitize=fuzzer-no-link,address,undefined -fno-sanitize-recover=undefined -fno-omit-frame-pointer"
mkdir -p "$b/bin"
cd "$b"
if [ ! -f Makefile ]; then
    gccdir=$(ls -d "$CONDA_PREFIX"/lib/gcc/x86_64-conda-linux-gnu/* | tail -1)
    sys="$CONDA_PREFIX/x86_64-conda-linux-gnu/sysroot"
    for p in clang clang++; do
        printf '#!/bin/sh\nexec %s-22 -Qunused-arguments --gcc-install-dir=%s --sysroot=%s "$@"\n' \
            "$p" "$gccdir" "$sys" > bin/$p
        chmod +x bin/$p
    done
    printf '#!/bin/sh\nCC=x86_64-conda-linux-gnu-cc exec x86_64-conda-linux-gnu-pkg-config "$@"\n' > bin/pkg-config
    chmod +x bin/pkg-config
    "$src/configure" --prefix="$b/inst" --without-documentation --without-python-bindings \
        CC="$b/bin/clang" CXX="$b/bin/clang++" PKG_CONFIG="$b/bin/pkg-config" \
        LDFLAGS="-Wl,-rpath,$CONDA_PREFIX/lib -L$CONDA_PREFIX/lib -fsanitize=address,undefined" \
        CFLAGS="-g -O1 $san" CXXFLAGS="-g -O1 $san" \
        CPPFLAGS="-isystem $CONDA_PREFIX/include" > configure.log 2>&1
fi
make -j "${BH_JOBS:-6}" libgeocal.la > build.log 2>&1
cxx=$(make -s --eval='bh-print: ; @echo $(CXX) $(AM_CPPFLAGS) $(CPPFLAGS)' bh-print)
# libtool does the link: it knows the libraries libgeocal needs. -static
# takes libgeocal.a: the shared one would be found after the installed
# libgeocal of the env (the rpath), which is not instrumented.
# shellcheck disable=SC2086
$cxx -pthread -g -O1 -fsanitize=fuzzer-no-link,address,undefined -fno-sanitize-recover=undefined \
    -I"$b" -c "$BH_DIR/fuzz_target.cc" -o "$b/fuzz_target.o"
# shellcheck disable=SC2086
./libtool --quiet --tag=CXX --mode=link $cxx -pthread -g -fsanitize=fuzzer,address,undefined \
    -static "$b/fuzz_target.o" libgeocal.la -o "$b/fuzz_target" \
    -Wl,-rpath,"$CONDA_PREFIX/lib" -L"$CONDA_PREFIX/lib"
echo "built $b/fuzz_target"
