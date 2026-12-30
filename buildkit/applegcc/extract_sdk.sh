#!/bin/bash
# extract_sdk.sh DMG -- three packages of your xcode_3.2.6_and_ios_sdk_4.3.dmg, each laid out below /opt/applegcc/xcode326/<package>/:
# the Mac OS X 10.4u SDK, gcc 4.0 (its libgcc) and DevSDK (Mach-O headers for build_ld64.sh).
#   /opt/applegcc/sdk/MacOSX10.4u.sdk     a link to the SDK in there
set -eu
DMG=${1:?the disk image}
ROOT=/opt/applegcc
W=$(mktemp -d)
for p in MacOSX10.4.Universal gcc4.0 DevSDK; do
    7z e -y -o"$W" "$DMG" "Xcode and iOS SDK/Packages/$p.pkg" > /dev/null
    # a .pkg is a xar archive; its Payload is a compressed cpio archive, which 7z may uncompress into `Payload~'
    7z e -y -o"$W/$p" "$W/$p.pkg" > /dev/null || [ $? -eq 1 ]        # 1 = warning only
    mkdir -p "$ROOT/xcode326/$p"
    if [ -f "$W/$p/Payload~" ]; then cat "$W/$p/Payload~"; else gzip -dc "$W/$p/Payload"; fi |
        (cd "$ROOT/xcode326/$p" && cpio -idm --quiet --no-absolute-filenames --no-preserve-owner)
done
rm -rf "$W"
mkdir -p "$ROOT/sdk"
ln -sfn "$(find "$ROOT/xcode326/MacOSX10.4.Universal" -maxdepth 3 -name MacOSX10.4u.sdk)" "$ROOT/sdk/MacOSX10.4u.sdk"
test -d "$ROOT/sdk/MacOSX10.4u.sdk/usr/include"
