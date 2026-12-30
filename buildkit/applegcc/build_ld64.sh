#!/bin/bash
# build_ld64.sh SOURCES -- Apple's ld64-97.17, the linker of Xcode 3.2.6, as the Linux program /opt/applegcc/ld64/ld. SOURCES holds its archive and
# MacPorts' patch with the libunwind headers; besides it takes the Mach-O headers of Xcode's DevSDK package (extract_sdk.sh), stand-ins for
# headers of Mac OS X (ld64shim/) and ld64-linux.patch. About two minutes.
set -e
SOURCES=${1:?folder with the archive}
HERE=$(cd "$(dirname "$0")" && pwd)
DEV=/opt/applegcc/xcode326/DevSDK/usr/include
W=$(mktemp -d)
I=$W/include
mkdir "$W/src"; cd "$W/src"
tar xzf "$SOURCES/ld64-97.17.tar.gz" --strip-components=1
patch -s -p0 < "$SOURCES/ld64-97-standalone-libunwind-headers.patch"
patch -s -p1 < "$HERE/ld64-linux.patch"

# Apple's headers one by one, so that nothing shadows Linux's own; seven that only have to be there are empty
cp -r "$HERE/ld64shim" "$I"
mkdir -p "$I/mach-o/ppc" "$I/mach-o/x86_64" "$I/mach/machine"
for f in mach-o/{loader,fat,nlist,stab,reloc,ranlib,compact_unwind_encoding,ppc/reloc,x86_64/reloc}.h mach/{machine,vm_prot}.h libunwind.h; do
    cp "$DEV/$f" "$I/$f"
done
touch "$I"/{AvailabilityMacros,mach/{mach_host,mach_init,mach_types,machine/thread_status},mach-o/{dyld_priv,getsect}}.h

: > src/ld/configure.h
FLAGS="-O1 -g -fno-delete-null-pointer-checks -fno-strict-aliasing -fwrapv -I$I -Isrc/abstraction -Isrc/ld -Isrc/ld/parsers -include $I/ld64shim.h -w -fpermissive -fno-access-control -std=gnu++98 -D__LITTLE_ENDIAN__=1"
g++ $FLAGS -c src/ld/ld.cpp &
g++ $FLAGS -c src/ld/Options.cpp
wait $!
gcc -O1 -g -w -c src/ld/debugline.c "$I/ld64shim.c"
mkdir -p /opt/applegcc/ld64
g++ -g ld.o Options.o debugline.o ld64shim.o -lcrypto -luuid -ldl -o /opt/applegcc/ld64/ld
rm -rf "$W"
