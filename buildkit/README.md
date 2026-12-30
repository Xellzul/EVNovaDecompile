# EV Nova build kit

Builds this repository's `sources/` into files byte for byte identical to the originals, in one Docker container. All
program code is compiled or linked from the toolchains; pictures, texts and signatures are copied from your files ("What is copied", below).
(Linux, macOS or Windows with Docker Desktop; `linux/amd64`, emulated on Apple Silicon).

| target | output in `buildkit/out/` | time |
|---|---|---|
| `win` | `win/EV Nova.exe`, EV Nova 1.0.10 for Windows | under 1 min |
| `win109` | `win109/EV Nova.exe`, 1.0.9 | as `win` |
| `win1061`, `win106` | `EV Nova.exe`, 1.0.6.1 and 1.0.6 | about 2 min |
| `ce` | `ce/EV Nova CE.exe`, the CE build of the same sources | under 1 min |
| `mac1010` | `mac1010/EV Nova`, the data fork of EV Nova 1.0.10 for Mac OS (Classic and Carbon), and `mac1010/EV Nova.rsrc`, its resource fork (the 68k program and the resources) | 20 to 30 min |
| `mac109`, `mac108`, `mac106`, `mac104`, `mac103`, `mac102`, `mac101`, `mac100` | the two forks of 1.0.9 down to 1.0.0 | each as `mac1010` |
| `mac111` | `mac111/EV Nova`, EV Nova 1.1.1 for Mac OS X (i386 and ppc) | about 2 min |

Times are for a Linux host; on Windows clone the repository inside WSL, whose disk Docker reads much faster.

## Build

1. Put the originals that `input-files/README.md` lists for your target into `input-files/`.
2. `docker build --platform linux/amd64 --build-context inputs=input-files -t evnova-buildkit buildkit`
   makes the image, once; about an hour for all targets. It checks each original's SHA-256, unpacks it, and prints the targets that it can build.
3. `docker run --rm --platform linux/amd64 --security-opt seccomp=unconfined -v "$PWD":/repo evnova-buildkit python3 /repo/buildkit/build.py win`
   builds a target of the table, or `all`. In PowerShell write `${PWD}`.

The end prints each output's SHA-256 beside the original's: IDENTICAL is every byte. An old Mac version has a second line, RSRC, for its
resource fork. `ce` has no original: BUILT.

`--no-pin-date` keeps the link time, `--unsigned` leaves the code signature off (`win`, `mac111`). `seccomp=unconfined` lets the Mac compiler
run without address randomisation, which its precompiled header needs. The image holds Apple's SDK, the Metrowerks tools and your game
copies: keep it private. Besides Ubuntu 20.04, its packages (Wine among them) and unicorn from PyPI nothing is downloaded.

## What is copied

These bytes come from your copy of the game. The log names them with their counts (`copied from your file`).

| version | art, dialogs, texts | signature | of file bytes |
|---|---|---|---|
| win 1.0.10 | 20,461 | 6,688 | 1,703,968 |
| win 1.0.9 | 20,461 | | 1,697,792 |
| win 1.0.6.1, 1.0.6 | 11,978 | | 1,691,648; 1,687,552 |
| mac 1.0.0 | 657,045 | | 3,004,008 + 1,986,277 |
| mac 1.0.1 | 657,322 | | 2,910,168 + 1,991,842 |
| mac 1.0.2, 1.0.3, 1.0.4 | 639,646 | | 2,922,616 to 2,928,616 + 1,977,481 to 1,981,866 |
| mac 1.0.6 | 695,125 | | 2,947,784 + 2,047,280 |
| mac 1.0.8 | 695,099 | | 3,042,776 + 2,068,378 |
| mac 1.0.9, 1.0.10 | 706,208 | | 3,162,024 + 2,115,791; 3,172,264 + 2,119,655 |
| mac 1.1.1 | | 11,008 + 11,312 | 2,419,936 |

- Windows art: the icon (764), the `CHNK` resource with the registration reminder's picture and texts (19,697; 8,614 in 1.0.6.x), and in 1.0.6.x a bitmap (2,600).
- Old Macs, resource fork: icons, pictures and a pattern (617,957 up to 1.0.4, 673,243 after), `CHNK` (8,614; 8,588 in 1.0.8; 19,697 from 1.0.9), dialogs, menus and texts
  (12,798 to 13,268), in 1.0.0 and 1.0.1 the font EV Font (17,676). With them come their names and attributes (about 960 bytes) and the order of all resources
  in the fork. `buildlib/rfork.py` lists the types and ids that may be copied (`COPIED`); any other resource that the kit does not make is an error.

These bytes no source can say either. They were read off the originals once and stand as constants or lists in the repository:

- Link dates: 4 bytes a Windows version; 16 an old Mac version, one for each container. `--no-pin-date` leaves them.
- The build date in the program's text, `kBuildDate` of `sources/include/gameconst.h`, where the original had the compiler's `__DATE__`.
- mac 1.1.1, `sources/mac/link/debugmap-1.1.1.tsv`: the link order, the paths of the source files on the original's build machine, the numbers of 39 static variables and
  constants, and 144 file times (576 bytes). The two slices' debug maps hold 37,881 bytes of such names.
- Leftover memory of the tools that wrote the files: 10 bytes ahead of the last container of the old Macs' data fork (zeros in 1.0.0, 1.0.6, 1.0.9 and 1.0.10), `leftover` in
  `buildlib/macppc.py`; 14 bytes in the map of each resource fork, `PINS` in `buildlib/rfork.py`.
- The order in which libraries, imports and thunks are linked: `sources/link/`, `sources/mac/link/`.

Linked from the toolchains you supply, as the originals were: Metrowerks' and Apple's own libraries (MSL, the runtimes, the QuickTime client, libgcc). One byte of
a constant in MSL's `math_x87.c` is patched and the debug MSL of win 1.0.6.x is compiled from its sources (`buildlib/win.py`).

## Layout

| | |
|---|---|
| `build.py` | the entry point |
| `buildlib/` | `host.py`: where each tool is. The steps, at the top of each file: `win.py` (`winold.py` for 1.0.6.x), `macppc.py`, `mac68k.py`, `mac111.py` |
| `unpack/` | the readers of the installers and disc images |
| `applegcc/` | builds Apple's gcc 4.0.1, assembler and linker |
