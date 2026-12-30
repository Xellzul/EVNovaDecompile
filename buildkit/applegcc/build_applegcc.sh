#!/bin/bash
# build_applegcc.sh SOURCES -- into /opt/applegcc, from the archives in SOURCES (about three minutes for each compiler):
#   <i686|powerpc>/bin/{xgcc,cc1,cc1obj,specs}   Apple's gcc 4.0.1, build 5494, as a Linux program that compiles C and Objective-C to assembly
#   cctools/libexec/as/<i386|ppc>/as, cctools/bin/{libtool,lipo,install_name_tool}   Apple's assembler and archive tools
#   lib/darwin_qsort.so   the Mac's qsort, preloaded into the compiler
set -e
SOURCES=${1:?folder with the archives}
HERE=$(cd "$(dirname "$0")" && pwd)
CCTOOLS=cctools-port-f01442232f185291c671578a81d74fe60eb189a2
PREFIX=/opt/applegcc
ROOT=$(mktemp -d)
cd "$ROOT"
tar xzf "$SOURCES/gcc_40-5494.tar.gz"
tar xzf "$SOURCES/$CCTOOLS.tar.gz"

# bison 3 no longer defines YYLEX, which the parser calls: the only change of the source
sed -i '36a #define YYLEX yylex ()' gcc_40-5494/gcc/c-parse.in

# gnu89 inline semantics, common symbols, no fortify, no warnings
CFLAGS="-O1 -g0 -std=gnu89 -fgnu89-inline -fcommon -D_FORTIFY_SOURCE=0 -w"

build_gcc() {       # TARGET [configure option]..
    local t=$1
    shift
    mkdir "$ROOT/obj-$t"; cd "$ROOT/obj-$t"
    CC=gcc-7 CFLAGS="$CFLAGS" "$ROOT/gcc_40-5494/configure" --disable-checking --disable-nls --disable-werror --enable-languages=c,objc \
        --prefix=$PREFIX/$t --build=x86_64-linux-gnu --host=x86_64-linux-gnu --target=$t-apple-darwin10 "$@"
    # the driver and the compilers alone: libgcc would need the Mac's assembler and linker
    make -j"$(nproc)" all-build-libiberty all-libiberty all-libcpp CFLAGS="$CFLAGS"
    make configure-gcc CFLAGS="$CFLAGS"
    make -C gcc CFLAGS="$CFLAGS" gengtype-yacc.c gengtype-yacc.h      # alone first: one bison run makes both, two at once spoil them
    make -C gcc -j"$(nproc)" CFLAGS="$CFLAGS" xgcc cc1 cc1obj specs
    mkdir -p $PREFIX/$t/bin
    cp gcc/xgcc gcc/cc1 gcc/cc1obj gcc/specs $PREFIX/$t/bin/
}
build_gcc i686 --with-arch=apple --with-tune=generic      # as Apple's own script configures it
build_gcc powerpc

cd "$ROOT/$CCTOOLS/cctools"
[ -f configure ] || ./autogen.sh
CC=clang CXX=clang++ ./configure --prefix=$PREFIX/cctools --target=i686-apple-darwin10
make -j"$(nproc)" -C libstuff
make -j"$(nproc)" -C as
make -C as install
make -C misc libtool lipo install_name_tool
mkdir -p $PREFIX/cctools/bin $PREFIX/lib
cp misc/libtool misc/lipo misc/install_name_tool $PREFIX/cctools/bin/
gcc -O2 -shared -fPIC -o $PREFIX/lib/darwin_qsort.so "$HERE/darwin_qsort.c"
rm -rf "$ROOT"
