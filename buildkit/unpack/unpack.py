#!/usr/bin/env python3
"""unpack.py INPUTS DEST -- lay out every tool, library and game copy the kit reads, from the original
downloads in one folder (input-files/README.md), the way their installers would, without running any.
Run by the Dockerfile; DEST is /opt/evnova, and build.ini names the folders below it. Every input is
optional: a target is laid out when all of its inputs are there, its game in DEST/game/<target>."""
import hashlib
import shutil
import subprocess
import sys
from pathlib import Path

import installshield
import macfs
import nsisb1

# the originals, as supplied: SHA256SUMS has the sum of each but your own licence file
INPUTS = {
    "cw92": "CW_Windows_9.2.exe",
    "cw93": "CW_Windows_9.3_Update.exe",
    "cw9lic": "CW_Windows_9_license.dat",
    "sym20": "CodeWarrior_for_Symbian_OS_2.0_Personal_Edition.zip",
    "sym30": "CodeWarrior_Development_Studio_for_SymbianOS_3.0.zip",
    "pro6": "CodeWarrior-Pro-6-win.zip",
    "pro62": "cw_pro_6.2_update_installer.sit",
    "pro63": "CodeWarrior6.image_.zip",
    "pro71": "CW_Tools_7.1.toast_.zip",
    "ic": "ICProgKit2.0.2.dsk.zip",
    "carbonlib": "CarbonLib_1.4GM_SDK.img.bin",
    "carbonlib131": "CarbonLib_1.3.1GM_SDK.img.bin",
    "qt6": "QT6SDK_Win.hqx",
    "cw83": "CW_v8_3.zip",
    "qt4": "qtwsdk.zip",
    "win": "EV_Nova_1.0.10_for_Windows.zip",
    "win109": "EV_Nova_Win_1.0.9.exe",
    "win1061": "EV_Nova_Win_1.0.6.1.exe",
    "win106": "EV_Nova_Win_1.0.6.exe",
    "mac1010": "EV_Nova_1.0.10.sit",
    "mac109": "EV_Nova_1.0.9_update.sit",
    "mac108": "EV_Nova_1.0.8.sit",
    "mac106": "EV_Nova_1.0.6.sit",
    "mac104": "EV_Nova_1.0.4.sit",
    "mac103": "EV_Nova_1.0.3_update.sit",
    "mac102": "EV_Nova_1.0.2.sit",
    "mac101": "EV_Nova_1.0.1.sit",
    "mac100": "EV_Nova_1.0.0.sit",
    "mac111": "EV_Nova_1.1.1_for_Mac_OS_X.dmg",
}
# the inputs each target needs besides its game; mac111 also needs the Xcode dmg and mac111-source/, built by the Dockerfile
WIN = ["cw92", "cw93", "cw9lic", "sym20", "sym30"]
MACPPC = ["pro6", "pro62", "pro63", "pro71", "ic", "carbonlib", "carbonlib131"]
TARGETS = {
    "win": WIN + ["qt6"], "win109": WIN + ["qt6"], "win1061": WIN + ["cw83", "qt4"], "win106": WIN + ["cw83", "qt4"], "mac111": [],
    **{t: MACPPC for t in ("mac1010", "mac109", "mac108", "mac106", "mac104", "mac103", "mac102", "mac101", "mac100")},
}
LINKER = Path("/opt/applegcc/ld64/ld")
XCODE = "xcode_3.2.6_and_ios_sdk_4.3.dmg and mac111-source/"
STUBS = Path("MacOS Support/Universal/Libraries/StubLibraries")
WORK = Path("/var/tmp/unpack")


def sh(*cmd):
    subprocess.run([str(c) for c in cmd], check=True, stdout=subprocess.DEVNULL)


def fresh(name):
    d = WORK / name
    shutil.rmtree(d, ignore_errors=True)
    d.mkdir(parents=True)
    return d


def write(path, data):
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_bytes(data)


def stub(dest, name, data, rsrc):
    """a stub library as CodeWarrior on Windows keeps it: the resource fork in RESOURCE.FRK beside it"""
    write(dest / STUBS / name, data)
    write(dest / STUBS / "RESOURCE.FRK" / name, rsrc)


def sha256(path):
    h = hashlib.sha256()
    with open(path, "rb") as f:
        for block in iter(lambda: f.read(1 << 20), b""):
            h.update(block)
    return h.hexdigest()


def check_inputs(src):
    """the inputs present, each checked; exits on a wrong copy"""
    sums = {name: sha for sha, name in (line.split() for line in (src / "SHA256SUMS").read_text().splitlines())}
    have = {key for key, name in INPUTS.items() if (src / name).is_file()}
    bad = [INPUTS[k] for k in sorted(have - {"cw9lic"}) if sha256(src / INPUTS[k]) != sums[INPUTS[k]]]
    if bad:
        sys.exit("unpack: not the expected copy (input-files/README.md): %s" % ", ".join(bad))
    return have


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


def cw83(src, dest):
    # CodeWarrior for Windows 8.0 with its 8.1, 8.2 and 8.3 patches, laid over in that order: mwcc 3.0.3 build 343, its
    # MSL and headers (no IDE, MFC, Java or Mac parts), and FlexLM 3.26; that disc's own licence
    cw = dest / "cw-win-8.3"
    clt, msl, runtime = "Other Metrowerks Tools/Command Line Tools", "MSL/MSL_", "x86 Dev - Standard "
    disc = {"Other Tools - Command Line Tools": clt, "MSL - C - Common": msl + "C/MSL_Common", "MSL - C - Win32": msl + "C/MSL_Win32",
            "MSL - C - x86": msl + "C/MSL_x86", "MSL - C++ - Common": msl + "C++/MSL_Common", "MSL - C++ - Win32": msl + "C++/MSL_Win32",
            "MSL - C++ - Precompiled_Headers": msl + "C++/MSL_Precompiled_Headers", "MSL - MSL_Extras - Common": msl + "Extras/MSL_Common",
            "MSL - MSL_Extras - Win32": msl + "Extras/MSL_Win32", runtime + "C - Sources": "", runtime + "C - Libraries": "",
            runtime + "C++ - Sources": "", runtime + "C++ - Libraries": ""}
    patch = {"MSL_C-Common": msl + "C/MSL_Common", "MSL_C-MSL Win32": msl + "C/MSL_Win32", "MSL_C-MSL X86": msl + "C/MSL_x86",
             "MSL_C++-Common": msl + "C++", "MSL_Extras-Common": msl + "Extras/MSL_Common", "MSL_Extras-Win32": msl + "Extras/MSL_Win32"}
    w = fresh("cw83")
    cd = "CW_v8_3/CodeWarrior_for_Windows_v8.0_CD1/"
    sh("7z", "e", "-y", "-o%s" % w, src / INPUTS["cw83"], cd + "data1.cab", cd + "data1.hdr", cd + "data2.cab",
       *[cd + "Updates/" + u for u in ("CW8.1_Update_Installer.exe", "CW_Pro8.2_Patch.exe", "CW_Pro8.3_Patch.exe")])

    def lay(cab, folders):
        for group, folder in folders.items():
            installshield.groups(str(cab), str(cw / folder), [group])
    lay(w / "data1.cab", disc)
    installshield.groups(str(w / "data1.cab"), str(cw), ["<Support>Language Independent OS Independent Files"], only="license.dat")
    for u, folders in (("CW8.1_Update_Installer", {"clt patch files": "", "x86 patch files": ""}),
                       ("CW_Pro8.2_Patch", dict(patch, **{"clt patch files": clt, "x86 patch files": ""})),
                       ("CW_Pro8.3_Patch", dict({k: patch[k] for k in list(patch)[:4]}, **{"clt patch files": clt, "x86 patch files": ""}))):
        sh("7z", "x", "-y", "-o%s" % (w / u), w / (u + ".exe"))
        lay(w / u / "Disk1" / "data1.cab", folders)


def pro6(src, dest):
    # CodeWarrior Pro 6 for Windows, its tools disc: MWLinkPPC, MWC68K, MWLink68K, the stub libraries, Open Transport's PPC debug
    # libraries (CodeWarrior.zip), and from its installer the licence and FlexLM 3.26
    w = fresh("pro6")
    sh("7z", "e", "-y", "-o%s" % w, src / INPUTS["pro6"], "CodeWarrior Pro 6/Tools.iso")
    sh("7z", "e", "-y", "-o%s" % w, w / "Tools.iso", "CodeWarrior.zip", "data1.cab", "data1.hdr", "data2.cab")
    (w / "Tools.iso").unlink()
    pro6 = dest / "cw-mac-pro6"
    sh("7z", "x", "-y", "-o%s" % pro6, w / "CodeWarrior.zip",
       *["Other Metrowerks Tools/Command Line Tools/%s.exe" % t for t in ("MWLinkPPC", "MWC68K", "MWLink68K")], "%s/*" % STUBS,
       "MacOS Support/OpenTransport/Open Tpt Client Developer/PPC Debug Libraries/*")
    installshield.groups(str(w / "data1.cab"), str(pro6), ["CodeWarrior IDE"], only="license.dat")
    installshield.groups(str(w / "data1.cab"), str(pro6), ["CodeWarrior IDE - Shared"], only="lmgr326b.dll")


def pro63_pro62(src, dest):
    # CodeWarrior Pro 6.3 (Mac): Universal Interfaces, MSL, MacHeaders and the runtime, data forks; its licence; its
    # 68k linker plugin and its compiler plugin, MW C/C++ PPC 2.4.1 build 0167
    w = fresh("pro63")
    sh("7z", "x", "-y", "-o%s" % w, src / INPUTS["pro63"])
    hfs = macfs.Hfs(next(w.rglob("CodeWarrior6.image")))
    pro63 = dest / "cw-mac-pro6.3"
    lic63 = None
    for parts, rec in hfs.files():
        if parts[:2] != ["Metrowerks CodeWarrior 6.0", "Metrowerks CodeWarrior"]:
            continue
        if parts[2:4] in (["MSL", "MSL_C"], ["MSL", "MSL_C++"], ["MacOS Support", "MacHeaders"], ["MacOS Support", "Libraries"],
                          ["MacOS Support", "Universal"]):
            write(pro63.joinpath(*[p.replace("/", "_") for p in parts[2:]]), hfs.forks(rec)[0])
        elif parts[2:] == ["license.dat"]:
            lic63 = hfs.forks(rec)[0]
        elif parts[2:] == ["CodeWarrior Plugins", "Linkers", "MacOS 68K Linker"]:
            linker = hfs.forks(rec)
        elif parts[2:] == ["CodeWarrior Plugins", "Compilers", "MW C/C++ PPC"]:
            compiler = hfs.forks(rec)
    del hfs
    shutil.rmtree(w)
    # the Mac compiler plugins of the CodeWarrior Pro 6.2 update: MW C/C++ PPC and 68K 2.4.1 build 0160, Pro 6.3's licence
    w = fresh("pro62")
    sh("unar", "-q", "-k", "visible", "-o", w, src / INPUTS["pro62"])
    update = (w / "CW Pro 6.2 Update Installer").read_bytes()
    for folder, name, forks in (("cw-mac-pro6.2-plugin", "MW C++ PPC", macfs.vise(update, "MW C/C++ PPC")),
                                ("cw-mac-pro6.2-plugin68k", "MW C++ 68K", macfs.vise(update, "MW C/C++ 68K")),
                                ("cw-mac-pro6.3-plugin", "MW C++ PPC", compiler),
                                ("cw-mac-pro6.3-linker68k", "MacOS 68K Linker", linker)):
        write(dest / folder / name, forks[0])
        write(dest / folder / (name + ".rsrc"), forks[1])
        write(dest / folder / "license.dat", lic63)


def pro71(src, dest):
    # the plugin of the CodeWarrior Pro 7.1 update: MW C/C++ PPC 2.4.6 build 222, and that disc's licence; the plugin the
    # same disc has installed, 7.0's, 2.4.5 build 199: four objects of the oldest mac versions; and 7.0's Universal
    # Interfaces 3.4 and Internet Config glue, which the 68k program's libraries use
    w = fresh("pro71")
    sh("7z", "x", "-y", "-o%s" % w, src / INPUTS["pro71"])
    hfs = macfs.Hfs(next(w.rglob("*.toast")))
    plug, old = dest / "cw-mac-pro7.1-plugin", dest / "cw-mac-pro7.0-plugin"
    for parts, rec in hfs.files():
        if parts == ["CW Pro 7.1 Update Installer"]:
            data, rsrc = macfs.vise(hfs.forks(rec)[0], "MW C-C++ PPC")
            write(plug / "MW C++ PPC", data)
            write(plug / "MW C++ PPC.rsrc", rsrc)
        elif parts == ["Metrowerks CodeWarrior", "license.dat"]:
            write(plug / "license.dat", hfs.forks(rec)[0])
            write(old / "license.dat", hfs.forks(rec)[0])
        elif parts[0] == "Metrowerks CodeWarrior" and parts[-1] == "MW C/C++ PPC":
            data, rsrc = hfs.forks(rec)
            write(old / "MW C++ PPC", data)
            write(old / "MW C++ PPC.rsrc", rsrc)
        elif parts[:3] == ["Metrowerks CodeWarrior", "MacOS Support", "Universal"] and (
                parts[3:5] == ["Interfaces", "CIncludes"] or parts[-1] == "ICGlueFar.o"):
            write((dest / "cw-mac-pro7.0").joinpath(*[p.replace("/", "_") for p in parts[1:]]), hfs.forks(rec)[0])
    del hfs
    shutil.rmtree(w)


def apple_stubs(src, dest):
    # Apple's Internet Config 2.0.2 Programmer's Kit and CarbonLib SDKs 1.4 and 1.3.1: their stub libraries
    w = fresh("ic")
    sh("7z", "x", "-y", "-o%s" % w, src / INPUTS["ic"])
    hfs = macfs.Hfs(next(w.rglob("*.dsk")))
    for parts, rec in hfs.files():
        if parts == ["APIs", "InternetConfigLib"]:
            stub(dest / "apple-ic-sdk-2.0.2", "InternetConfigLib", *hfs.forks(rec))
    for key, version in (("carbonlib", "1.4"), ("carbonlib131", "1.3.1")):
        w = fresh(key)
        macfs.ndif(src / INPUTS[key], w / "vol.raw")
        stub(dest / ("apple-carbonlib-sdk-" + version), "CarbonLib",
             *macfs.HfsPlus(w / "vol.raw").file(["Carbon Support", "CarbonLib", "Stub", "CarbonLib"]))


def qt6(src, dest):
    # Apple's QuickTime 6 SDK for Windows (BinHex around a zip): qtmlClient.lib
    w = fresh("qt6")
    sh("unar", "-q", "-o", w, src / INPUTS["qt6"])
    sh("7z", "e", "-y", "-o%s" % (dest / "apple-quicktime-6-sdk"), w / "QT6SDK.zip",
       "QT6 SDK (Win)/Interfaces & Libraries/QTDevWin/Libraries/qtmlClient.lib")


def qt4(src, dest):
    # Apple's QuickTime 4.0 SDK for Windows: its qtmlClient.lib
    sh("7z", "e", "-y", "-o%s" % (dest / "apple-quicktime-4-sdk"), src / INPUTS["qt4"], "Libraries/qtmlClient.lib")


def win109(src, dest):
    sh("7z", "e", "-y", "-o%s" % (dest / "game" / "win109"), src / INPUTS["win109"], "EV Nova.exe")


def win1061(src, dest, key="win1061", sha="c4967daab5c743b67c3c5752198d9ee896af11f8adf7ec6494bd271c729d173c"):
    write(dest / "game" / key / "EV Nova.exe", nsisb1.find(src / INPUTS[key], lambda f: hashlib.sha256(f).hexdigest() == sha))


def win106(src, dest):
    win1061(src, dest, "win106", "2218edb93509f52ab142840e48d1dd865305f3add1cc3161954b87eca158366c")


def win(src, dest):
    w = fresh("win")
    sh("7z", "x", "-y", "-o%s" % w, src / INPUTS["win"], "EV Nova 1.0.10 for Windows/EV Nova 1.0.10.exe")
    sh("7z", "e", "-y", "-o%s" % (dest / "game" / "win"), w / "EV Nova 1.0.10 for Windows" / "EV Nova 1.0.10.exe",
       "EV Nova.exe")


def macppc(key, folder):
    """the step that lays out one old Mac version, FOLDER of its archive: the application's data fork, and its resource fork as a file"""
    def step(src, dest):
        w = fresh(key)
        sh("unar", "-q", "-k", "visible", "-o", w, src / INPUTS[key])
        app, g = w / folder, dest / "game" / key
        write(g / "EV Nova", (app / "EV Nova").read_bytes())
        write(g / ".rsrc" / "EV Nova", macfs.appledouble_rsrc(app / "EV Nova.rsrc"))
        shutil.rmtree(w)
    step.__name__ = key
    return step, [key]


def mac111(src, dest):
    w = fresh("mac111")
    app = "EV Nova/EV Nova.app/Contents/"
    names = ["AmbrosiaTools", "ASWDebug", "ShortcutRecorder"]
    sh("7z", "x", "-y", "-o%s" % w, src / INPUTS["mac111"], app + "MacOS/EV Nova",
       *[app + "Frameworks/%s.framework/Versions/A/%s" % (n, n) for n in names])
    (dest / "game").mkdir(parents=True, exist_ok=True)
    shutil.move(str(w / app), str(dest / "game" / "mac111"))


# each unpacking step and the inputs it reads
STEPS = [(cw83, ["cw83"]), (qt4, ["qt4"]), (win109, ["win109"]), (win1061, ["win1061"]), (win106, ["win106"]),
         macppc("mac1010", "EV Nova 1.0.10"), macppc("mac109", "EV Nova 1.0.9 update/put in EV Nova folder"), macppc("mac108", "EV Nova 1.0.8"),
         macppc("mac106", "EV Nova 1.0.6"), macppc("mac104", "EV Nova 1.0.4"), macppc("mac103", "EV Nova 1.0.3 update/put in EV Nova folder"),
         macppc("mac102", "EV Nova 1.0.2"), macppc("mac101", "EV Nova 1.0.1"), macppc("mac100", "EV Nova 1.0.0"),
         (cw9, ["cw92", "cw93", "cw9lic"]), (sym20, ["sym20"]), (sym30, ["sym30"]),
         (pro6, ["pro6"]), (pro63_pro62, ["pro63", "pro62"]), (pro71, ["pro71"]), (apple_stubs, ["ic", "carbonlib", "carbonlib131"]), (qt6, ["qt6"]),
         (win, ["win"]), (mac111, ["mac111"])]


def main(src, dest):
    src, dest = Path(src), Path(dest)
    print("checking the inputs in %s ..." % src)
    have, targets, used = check_inputs(src), [], set()
    for t, tools in TARGETS.items():
        gone = [INPUTS[k] for k in tools + [t] if k not in have] + ([XCODE] if t == "mac111" and not LINKER.is_file() else [])
        if gone:
            print("  %-8s left out: no %s" % (t, ", ".join(gone)))
        else:
            targets.append(t)
            used |= {*tools, t}
    for step, keys in STEPS:
        if set(keys) <= used:
            print("unpacking: %s" % step.__name__)
            step(src, dest)
            shutil.rmtree(WORK, ignore_errors=True)
    print("unpack: done; targets: %s" % (" ".join(targets) or "none"))


if __name__ == "__main__":
    main(*sys.argv[1:3])
