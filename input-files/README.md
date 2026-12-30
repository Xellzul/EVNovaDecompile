# Input files

Files needed to build this game. Check a copy with sha256sum -c --ignore-missing SHA256SUMS.

| file | what it gives | where from | bytes |
|---|---|---|---|
| `EV_Nova_1.1.1_for_Mac_OS_X.dmg` | the original: to compare with, and to take its signatures from; Ambrosia's frameworks, to link with | https://macintoshgarden.org/games/escape-velocity-nova | 94465034 |
| `xcode_3.2.6_and_ios_sdk_4.3.dmg` | Apple's Xcode 3.2.6: the Mac OS X 10.4u SDK, gcc's own library | archive.org item `0-GFortran-Xcode-GCC` | 4443150993 |
| `mac111-source/gcc_40-5494.tar.gz` | Apple's gcc 4.0.1, build 5494 | https://distfiles.macports.org/apple-gcc40/gcc_40-5494.tar.gz | 40546880 |
| `mac111-source/cctools-port-f01442232f185291c671578a81d74fe60eb189a2.tar.gz` | Apple's assembler and archive tools, for Linux | https://github.com/tpoechtrager/cctools-port/archive/f01442232f185291c671578a81d74fe60eb189a2.tar.gz | 2613510 |
| `mac111-source/ld64-97.17.tar.gz` | Apple's linker; a browser saves it as `ld64-ld64-97.17.tar.gz`: rename it | https://github.com/apple-oss-distributions/ld64/archive/refs/tags/ld64-97.17.tar.gz | 418239 |
| `mac111-source/ld64-97-standalone-libunwind-headers.patch` | headers that the linker's source leaves out | https://distfiles.macports.org/ld64/ld64-97-standalone-libunwind-headers.patch | 141802 |