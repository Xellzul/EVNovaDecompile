#!/usr/bin/env python3
"""unpack.py INPUTS DEST -- lay out the tools, the library and the game's exe that the kit reads, from the original downloads
(input-files/README.md lists them), the way their installers would, without running any. The Dockerfile runs it."""
import hashlib
import shutil
import subprocess
import sys
from pathlib import Path

import installshield

# the originals; SHA256SUMS has the sum of each but your own licence file
INPUTS = {
    "cw92": "CW_Windows_9.2.exe",
    "cw93": "CW_Windows_9.3_Update.exe",
    "cw9lic": "CW_Windows_9_license.dat",
    "sym20": "CodeWarrior_for_Symbian_OS_2.0_Personal_Edition.zip",
    "sym30": "CodeWarrior_Development_Studio_for_SymbianOS_3.0.zip",
    "qt6": "QT6SDK_Win.hqx",
    "win1010": "EV_Nova_1.0.10_for_Windows.zip",
}
WORK = Path("/var/tmp/unpack")


def sh(*cmd):
    subprocess.run([str(c) for c in cmd], check=True, stdout=subprocess.DEVNULL)


def fresh(name):
    d = WORK / name
    shutil.rmtree(d, ignore_errors=True)
    d.mkdir(parents=True)
    return d


def check_inputs(src):
    sums, bad = dict(reversed(line.split()) for line in (src / "SHA256SUMS").read_text().splitlines()), 0
    for key, name in INPUTS.items():
        p = src / name
        if not p.is_file():
            what = "MISSING"
        else:
            h = hashlib.sha256()
            with open(p, "rb") as f:
                for block in iter(lambda: f.read(1 << 20), b""):
                    h.update(block)
            what = "ok" if key == "cw9lic" or h.hexdigest() == sums[name] else "WRONG"
        print("  %-8s %s" % (what, name))
        bad += what != "ok"
    if bad:
        sys.exit("unpack: %d input(s) missing or not the expected copy (input-files/README.md)" % bad)


def cw9(src, dest):
    # CodeWarrior for Windows 9.2 and its 9.3 update: mwcc, mwld, mwwinrc 3.2.4 build 418
    cw = dest / "cw-win-9.2-with-9.3-update"
    w = fresh("cw92")
    sh("7z", "x", "-y", "-o%s" % w, src / INPUTS["cw92"])
    installshield.groups(str(w / "data1.cab"), str(cw), ["Tools"])
    w = fresh("cw93")
    installshield.sfx7(src / INPUTS["cw93"], str(w))
    installshield.groups(str(w / "Disk1" / "data1.cab"), str(cw), ["Patch Files"])
    shutil.copyfile(src / INPUTS["cw9lic"], cw / "license.dat")


def sym20(src, dest):
    # CodeWarrior for Symbian Personal 2.0: mwccsym2 2.4.7 build 335 and FlexLM 3.26
    w = fresh("sym20")
    sh("7z", "x", "-y", "-o%s" % w, src / INPUTS["sym20"])
    installshield.groups(str(w / "data1.cab"), str(dest / "cw-symbian-2.0-personal"), ["!!ALL FILES!!"])


def sym30(src, dest):
    # CodeWarrior for Symbian OS 3.0: its Symbian Support MSL headers only
    w = fresh("sym30")
    sh("7z", "x", "-y", "-o%s" % w, src / INPUTS["sym30"], "Setup/data*")
    installshield.groups(str(w / "Setup" / "data1.cab"), str(dest / "cw-symbian-3.0" / "Symbian_Support"), ["Symbian Support"])


def qt6(src, dest):
    # Apple's QuickTime 6 SDK for Windows (BinHex around a zip): qtmlClient.lib
    w = fresh("qt6")
    sh("unar", "-q", "-o", w, src / INPUTS["qt6"])
    sh("7z", "e", "-y", "-o%s" % (dest / "apple-quicktime-6-sdk"), w / "QT6SDK.zip",
       "QT6 SDK (Win)/Interfaces & Libraries/QTDevWin/Libraries/qtmlClient.lib")


def game(src, dest):
    w = fresh("win1010")
    sh("7z", "x", "-y", "-o%s" % w, src / INPUTS["win1010"], "EV Nova 1.0.10 for Windows/EV Nova 1.0.10.exe")
    sh("7z", "e", "-y", "-o%s" % (dest / "game"), w / "EV Nova 1.0.10 for Windows" / "EV Nova 1.0.10.exe",
       "EV Nova.exe")


def main(src, dest):
    src, dest = Path(src), Path(dest)
    print("checking the inputs in %s ..." % src)
    check_inputs(src)
    for step in (cw9, sym20, sym30, qt6, game):
        print("unpacking: %s" % step.__name__)
        step(src, dest)
        shutil.rmtree(WORK, ignore_errors=True)


if __name__ == "__main__":
    main(*sys.argv[1:3])
