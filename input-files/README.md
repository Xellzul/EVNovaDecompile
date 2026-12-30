# Input files

Files needed to build this game. Check a copy with sha256sum -c --ignore-missing SHA256SUMS.

| file | what it gives | where from | bytes |
|---|---|---|---|
| `EV_Nova_1.0.10_for_Windows.zip` | the original exe: to compare with, and to take its icon, registration window and signature from | https://macintoshgarden.org/games/escape-velocity-nova | 77558533 |
| `CW_Windows_9.2.exe` | CodeWarrior for Windows 9.2: libraries, headers | archive.org item `cwpro9`, inside `Metrowerks CodeWarrior for Windows 9.4.7z` | 221461396 |
| `CW_Windows_9.3_Update.exe` | its update: compiler and linker 3.2.4 build 418 | archive.org item `ftp-metrowerks-updates-archive`, `CWWindows9/` in `ftp_metrowerks_updates.7z` | 54669609 |
| `CW_Windows_9_license.dat` | your CodeWarrior 9 licence, `license.dat`, renamed | as `CW_Windows_9.2.exe` | any |
| `CodeWarrior_for_Symbian_OS_2.0_Personal_Edition.zip` | the compiler of Ambrosia's libraries, 2.4.7 build 335 | archive.org item `nokia_sdks_n_dev_tools` | 46083242 |
| `CodeWarrior_Development_Studio_for_SymbianOS_3.0.zip` | the C library's headers of 2001 | archive.org item `cw_mobile` | 96671512 |
| `QT6SDK_Win.hqx` | Apple's QuickTime 6 SDK for Windows: `qtmlClient.lib` | discmaster.textfiles.com, `ftp.apple.com/developer/Development_Kits/` | 4425850 |