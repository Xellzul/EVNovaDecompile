"""EV Nova.exe for Windows, 1.0.6 to 1.0.10, and the EV Nova CE build of 1.0.10 (-DCEFIX), with the original
Metrowerks tools: mwcc 3.2.4 b418 for the game, mwccsym2 2.4.7 b335 for zlib/libpng/REGGIE,
mwwinrc for the resources, mwld for the archives and the link. VERSIONS says what differs; 1.0.6 and
1.0.6.1 take mwcc 3.0.3 b343 and its linker, sources staged by winold.py, and a debug MSL built here.

  1. compile every sources/**.c (not include/, mac/, win106/; cefix/ only for CE), each on the flag
     line of its `// COMPILE:` marker and the compiler of its `// COMPILER:` marker (1.0.6.x: winold.py's lines)
  2. math_x87.obj: MSL's own source with cbrt's coefficient spelled as the exe's; 1.0.6.x:
     the whole debug MSL from CodeWarrior 8.3's sources
  3. the members of the QuickTime client library that lie among our objects
  4. rt.lib and qt.lib by `mwld -library`, members and pull order from sources/link/*.txt
  5. the resources: evnova.rc by mwwinrc, the icons and CHNK read out of the user's own exe
  6. the link, then the post-steps: the date pin, the signature copied from the user's exe (win),
     the large-address-aware bit (CE)
"""
import bisect
import concurrent.futures
import re
import shutil
import struct

from . import coff, pe, winold
from .host import JOBS, PATHS, REPO, BuildError, exe_env, run_exe, say, winlist, winpath

SOURCES = REPO / "sources"
BASELINE = ["-opt", "level=4,intrinsics", "-enum", "min", "-Cpp_exceptions", "off", "-D_MSL_USE_INLINE=0"]
MARKER = re.compile(r"^\s*//\s*COMPILE:\s*(.+)$")
COMPILER = re.compile(r"^\s*//\s*COMPILER:\s*(.+)$")
SYM335 = "mwccsym2 2.4.7 build 335"
SYM335_MSL2001 = "mwccsym2 2.4.7 build 335 + MSL 2001"
# four functions that the exe holds twice, the port's and QuickTime's, by the names our sources call the latter
QT_RENAMED = {"_" + n: "_QT" + n for n in ("DisposeGWorld", "GetPixBaseAddr", "GetGWorldDevice", "GetGWorldPixMap")}
# target: NOVA_VER, NOVA_REV of the two 1.0.6 releases, the original's link time
VERSIONS = {"win": (10010, None, 0x449CBBC3), "ce": (10010, None, 0x449CBBC3), "win109": (10009, None, 0x43945AD5),
            "win1061": (10006, 1, 0x3F55CBFA), "win106": (10006, 0, 0x3F0D758C)}


class Tools:
    """The Windows toolchain."""

    cw83 = None                                  # CodeWarrior 8.3, 1.0.6.x alone

    def __init__(self):
        cw = self.cw = PATHS["codewarrior"]
        cli = cw / "Other Metrowerks Tools" / "Command Line Tools"
        self.mwcc, self.mwld, self.mwwinrc = cli / "mwcc.exe", cli / "mwld.exe", cli / "mwwinrc.exe"
        self.mwccsym2 = PATHS["symbian"] / "Other_Metrowerks_Tools" / "Command Line Tools" / "mwccsym2.exe"
        self.sym_msl = PATHS["symbian3"] / "Symbian_Support" / "MSL"
        self.dlls = [cw / "Bin", PATHS["symbian"] / "bin"]     # LMGR8C.dll (418), LMGR326B.dll (335)
        self.license = PATHS["license"]
        self.includes = [cw / p for p in (
            "MSL/MSL_C/MSL_Common/Include", "MSL/MSL_C/MSL_Win32/Include", "MSL/MSL_C/MSL_X86",
            "MSL/MSL_C++/MSL_Common/Include", "MSL/MSL_Extras/MSL_Common/Include", "MSL/MSL_Extras/MSL_Win32/Include",
            "Win32-x86 Support/Headers/Win32 SDK", "Win32-x86 Support/Headers/Precompiled Headers",
            "Win32-x86 Support/Headers/Prefix Files", "Win32-x86 Support/Headers/VCPP Headers",
            "Win32-x86 Support/Headers/Alloca", "Win32-x86 Support/Headers/Intrinsics", "MSL/MSL_C++/MSL_Precompiled_Headers")]
        # libpng 1.2.7 was built against the 2001 MSL that CodeWarrior for Symbian v3.0 ships
        self.includes_msl2001 = [self.sym_msl / p for p in (
            "MSL_C/MSL_Common/include", "MSL_C/MSL_Win32/include", "MSL_C/MSL_x86", "MSL_CPP/MSL_Common/include")] + \
            [cw / p for p in ("Win32-x86 Support/Headers/Win32 SDK", "Win32-x86 Support/Headers/Prefix Files",
                              "Win32-x86 Support/Headers/VCPP Headers")]
        self.libdirs = [cw / p for p in (
            "Win32-x86 Support/Libraries/Runtime/Libs", "Win32-x86 Support/Libraries/Win32 SDK",
            "MSL/MSL_C/MSL_Win32/Lib/x86", "MSL/MSL_C++/MSL_Win32/Lib/x86", "MSL/MSL_Extras/MSL_Win32/Lib/x86")]

    def old(self):
        """CodeWarrior 8.3 in the place of 9.3 for the game and the link (1.0.6.x); the other compilers stay"""
        cw = PATHS["codewarrior83"]
        cli = cw / "Other Metrowerks Tools" / "Command Line Tools"
        self.cw83, self.mwcc, self.mwld = cw, cli / "mwcc.exe", cli / "mwld.exe"
        self.license83 = cw / "license.dat"
        self.includes83 = [cw / p.relative_to(self.cw) for p in self.includes if "MSL_Precompiled" not in str(p)]
        self.includes83 = [cw / "MSL" / "MSL_C" / "MSL_x86" if p.name == "MSL_X86" else p for p in self.includes83]
        self.libdirs = [cw / "Win32-x86 Support" / "Libraries" / p for p in ("Runtime/Libs", "Win32 SDK")]

    def env83(self, **more):
        lic = winpath(self.license83)
        return exe_env([self.mwcc.parent], **dict(dict(LM_LICENSE_FILE=lic, METROWKS_LICENSE_FILE=lic,
                                                       MWCWinx86Includes=winlist(self.includes83)), **more))

    def env(self, **more):
        base = dict(LM_LICENSE_FILE=winpath(self.license), METROWKS_LICENSE_FILE=winpath(self.license),
                    MWCWinx86Includes=winlist(self.includes))
        base.update(more)
        return exe_env(self.dlls, **base)


# -- 1. compile ------------------------------------------------------------------------------------
def sources_for(cefix):
    out, stems = [], {}
    for p in sorted(SOURCES.rglob("*.c")):
        parts = p.relative_to(SOURCES).parts
        if parts[0] in ("include", "mac", "win106") or (parts[0] == "cefix" and not cefix):
            continue
        if p.stem.lower() in stems:
            raise BuildError("two sources with the stem %s: %s, %s" % (p.stem, stems[p.stem.lower()], p))
        stems[p.stem.lower()] = p
        out.append(p)
    return out


def todo_new(target):
    """[(source, compiler name or None, flags, objects that must agree)] of 1.0.9, 1.0.10 and CE"""
    out = []
    for src in sources_for(target == "ce"):
        head = src.read_text(encoding="latin-1").splitlines()[:30]
        flags = next((MARKER.match(l).group(1).split() for l in head if MARKER.match(l)), BASELINE)
        which = next((COMPILER.match(l).group(1).strip() for l in head if COMPILER.match(l)), None)
        out.append((src, which, flags + ["-DNOVA_VER=%d" % VERSIONS[target][0]] + (["-DCEFIX"] if target == "ce" else []), 2 if which else 1))
    return out


def compile_one(t, src, which, flags, need, include, objdir):
    """Builds 335 and 343 now and then write another object for the same text: compiled until NEED of them agree but for their date,
    under one name, which the object holds."""
    cc, env = t.mwcc, t.env83() if t.cw83 else t.env()
    if which:
        if which not in (SYM335, SYM335_MSL2001):
            raise BuildError("%s: unknown // COMPILER: %r" % (src.name, which))
        cc, env = t.mwccsym2, t.env(MWCSym2Includes=winlist(t.includes_msl2001 if which == SYM335_MSL2001 else t.includes))
        if which == SYM335_MSL2001:
            flags = flags + ["-D_MSL_TRUE=1"]    # that MSL's cerrno names a macro its ansi_parms.h never defines
    flags = [winpath(f) if i and flags[i - 1] == "-i" else f for i, f in enumerate(flags)] + ["-i", winpath(include)]
    seen = {}
    for n in range(12):
        obj = objdir / ("try%d" % (n % 2)) / (src.stem + ".o")
        obj.parent.mkdir(exist_ok=True)
        if obj.exists():
            obj.unlink()
        rc, msg = run_exe(cc, ["-c"] + flags + ["-o", winpath(obj), winpath(src)], cwd=include.parent.parent, env=env)
        if rc or not obj.exists():
            raise BuildError("compile failed: %s\n%s" % (src, msg[-3000:]))
        b = obj.read_bytes()
        key = b[:4] + b[8:]
        seen[key] = seen.get(key, 0) + 1
        if seen[key] == need:
            obj.replace(objdir / obj.name)
            if len(seen) > 1:
                say("    %s: %d different objects in %d compiles, %d agree" % (src.name, len(seen), n + 1, need))
            return
    raise BuildError("%s: 12 compiles, no %d objects agree" % (src.name, need))


def compile_all(objdir, target):
    t, rev, sources = Tools(), VERSIONS[target][1], SOURCES
    objdir.mkdir(parents=True, exist_ok=True)
    for old in objdir.glob("*.o"):
        old.unlink()
    if rev is None:
        todo = todo_new(target)
    else:
        t.old()
        stage = objdir.parent / "stage"
        shutil.rmtree(stage, ignore_errors=True)
        sources = stage / "sources"
        todo = [(sources / rel, which, flags + ["-DNOVA_VER=10006"], 3 if rel.stem in winold.UNSTABLE else 2)
                for rel, which, flags in winold.stage(stage, rev)]
    say("  compiling %d files, %d of them twice or more (%d at a time) ..." % (len(todo), sum(x[3] > 1 for x in todo), JOBS))
    with concurrent.futures.ThreadPoolExecutor(JOBS) as ex:
        for f in [ex.submit(compile_one, t, *x, sources / "include", objdir) for x in todo]:
            f.result()
    return t


# -- 2. MSL's math_x87 with the exe's cbrt coefficient ---------------------------------------------
def math_x87(t, outdir):
    """mwcc converts 0.1950252994681516 through its 80-bit mantissa onto a rounding tie, so every stock
    MSL_All_x86.lib holds pool byte 0x58 where the exe has 0x57; the longer spelling converts to the exe's."""
    src = outdir / "src"
    shutil.rmtree(src, ignore_errors=True)
    src.mkdir(parents=True)
    msl = t.cw / "MSL" / "MSL_C"
    shutil.copyfile(msl / "MSL_X86" / "math_x87.c", src / "math_x87.c")
    text = (msl / "MSL_Common" / "Src" / "math.c").read_bytes()
    old, new = b"0.1950252994681516", b"0.19502529946815159"
    if text.count(old) != 1:
        raise BuildError("MSL math.c: cbrt's coefficient found %d times, expected once" % text.count(old))
    (src / "math.c").write_bytes(text.replace(old, new))
    (src / "pfx.h").write_text("#pragma avoid_ebp on\n")
    inc = [src] + [t.cw / p for p in (
        "MSL/MSL_C/MSL_Common/Include", "MSL/MSL_C/MSL_Win32/Include", "MSL/MSL_C/MSL_X86", "MSL/MSL_C/MSL_Common/Src",
        "MSL/MSL_C/MSL_Win32/Src", "MSL/MSL_C++/MSL_Common/Include", "MSL/MSL_Extras/MSL_Common/Include",
        "MSL/MSL_Extras/MSL_Win32/Include", "Win32-x86 Support/Headers/Win32 SDK", "Win32-x86 Support/Headers/Prefix Files")]
    obj = outdir / "math_x87.obj"
    rc, msg = run_exe(t.mwcc, ["-c", "-opt", "level=4,intrinsics", "-lang", "c99", "-enum", "min",
                               "-Cpp_exceptions", "off", "-str", "noreadonly", "-prefix", winpath(src / "pfx.h"),
                               winpath(src / "math_x87.c"), "-o", winpath(obj)], env=t.env(MWCWinx86Includes=winlist(inc)))
    if rc or not obj.exists():
        raise BuildError("math_x87.c failed to compile\n" + msg[-2000:])
    # the library member carries no .drectve text: empty the section (mwld ignores a zero-sized one)
    b = bytearray(obj.read_bytes())
    nsec, _ts, _symp, _nsym, opt = struct.unpack_from("<HIIIH", b, 2)
    for k in range(nsec):
        o = 20 + opt + 40 * k
        if bytes(b[o:o + 8]).rstrip(b"\0") == b".drectve":
            raw, ptr = struct.unpack_from("<II", b, o + 16)
            b[ptr:ptr + raw] = b"\0" * raw
            struct.pack_into("<I", b, o + 16, 0)
    obj.write_bytes(bytes(b))


# the debug MSL of 1.0.6.x: where its sources and headers are in CodeWarrior 8.3
MSL_SOURCES = ["MSL/MSL_C/MSL_Common/Src", "MSL/MSL_C/MSL_Win32/Src", "MSL/MSL_C/MSL_x86", "MSL/MSL_C++/MSL_Common/Src",
               "MSL/MSL_Extras/MSL_Common/Src", "MSL/MSL_Extras/MSL_Win32/Src", "Win32-x86 Support/Libraries/Runtime/(Sources)"]
MSL_HEADERS = ["MSL/MSL_C/MSL_Common/Include", "MSL/MSL_C/MSL_Win32/Include", "MSL/MSL_C/MSL_x86", "MSL/MSL_C/MSL_x86/AMD_K63D_NOW",
               "MSL/MSL_C++/MSL_Common/Include", "MSL/MSL_C++/MSL_Precompiled_Headers/Src", "MSL/MSL_Extras/MSL_Common/Include",
               "MSL/MSL_Extras/MSL_Common/Include/sys", "MSL/MSL_Extras/MSL_Win32/Include",
               "Win32-x86 Support/Libraries/Runtime/(Sources)"] + \
              ["Win32-x86 Support/Headers/" + d for d in ("Alloca", "VCPP Headers", "Win32 SDK", "Win32 SDK/gl", "Win32 SDK/i386",
                                                          "Win32 SDK/sys", "Win32 SDK/vc5", "Win32 SDK/win95")]


def debug_msl(t, outdir):
    """MSL_All_x86_D.lib as the exe holds it: the shipped one is older than its own patched sources. Members in the shipped
    order; ccinit, cexc and ctls have no source and locale is there twice: those are the shipped members."""
    outdir.mkdir(parents=True, exist_ok=True)
    src = {}
    for d in MSL_SOURCES:
        for p in sorted((t.cw83 / d).iterdir()):
            if p.suffix.lower() in (".c", ".cpp", ".cp") and src.setdefault(p.name.lower(), p) != p:
                raise BuildError("debug MSL: two sources named %s" % p.name)
    env = t.env83(MWCWinx86Includes=winlist(t.cw83 / d for d in MSL_HEADERS))
    members, todo = [], []
    for name, body in coff.members(t.libdirs[0] / "MSL_All_x86_D.lib"):
        obj = outdir / name
        if obj in members:
            obj = outdir / ("2" + name)
        members.append(obj)
        stem = name[:-4].lower()
        text = next((src[stem + x] for x in (".c", ".cpp", ".cp") if stem + x in src), None)
        if text is None or stem == "locale":
            obj.write_bytes(body)
        else:
            todo.append((obj, text))

    def one(obj, text):
        if obj.exists():
            obj.unlink()
        cxx = text.suffix.lower() != ".c" or "Runtime" in text.parts
        rc, msg = run_exe(t.mwcc, ["-c", "-opt", "off", "-inline", "off", "-enum", "min", "-sym", "codeview", "-Cpp_exceptions",
                                   "on" if cxx else "off", "-o", winpath(obj), winpath(text)], cwd=outdir, env=env)
        if rc or not obj.exists():
            raise BuildError("debug MSL: %s failed\n%s" % (text.name, msg[-2000:]))
    with concurrent.futures.ThreadPoolExecutor(JOBS) as ex:
        for f in [ex.submit(one, *x) for x in todo]:
            f.result()
    say("  debug MSL: %d members, %d compiled" % (len(members), len(todo)))
    return mwld_library(t, outdir / "MSL_All_x86_D.lib", members)


# -- 3. the QuickTime client-library members -------------------------------------------------------
def qt_members(qtlib, objdir, outdir, names):
    """qt_<member> for each of NAMES, without a name that our objects define too."""
    lib = {}
    for name, body in coff.members(qtlib / "qtmlClient.lib"):
        lib.setdefault(name, []).append(body)
    ours = {n for o in objdir.glob("*.o") for n in coff.defined(o.read_bytes())}
    outdir.mkdir(parents=True, exist_ok=True)
    for name in names:
        if len(lib.get(name, [])) != 1:
            raise BuildError("qtmlClient.lib: %d members named %s" % (len(lib.get(name, [])), name))
        b = lib[name][0]
        both = {n: "__qtmlshadow" + n for n in coff.defined(b) & ours}
        (outdir / ("qt_" + name)).write_bytes(coff.rename(b, {**both, **QT_RENAMED}))


# -- 4. the link order -----------------------------------------------------------------------------
def mwld_library(t, lib, members):
    """An archive written by the version's own mwld."""
    rsp = lib.with_suffix(".rsp")
    rsp.write_text("".join('"%s"\n' % winpath(m) for m in members))
    if lib.exists():
        lib.unlink()
    rc, msg = run_exe(t.mwld, ["-library", "-nostdlib", "-o", winpath(lib), "@" + winpath(rsp)], env=t.env83() if t.cw83 else t.env())
    if not lib.exists():
        raise BuildError("mwld -library did not write %s\n%s" % (lib.name, msg[-2000:]))
    return lib


def link_order(t, objdir, work, target, qtlib):
    """sources/link/objects-*.txt and pull-*.txt; CE has 1.0.10's, its own objects behind the game's, and pulls no import that it does
    not use. Returns (inputs, -include names)."""
    lists = "win" if VERSIONS[target][1] is None else "win106"
    plain, members, listed = [], {"rt": [], "qt": []}, set()
    objects = "sources/link/objects-%s.txt" % lists
    lines = [line.split(" ", 1) for line in (REPO / objects).read_text().splitlines()]
    qt_members(qtlib, objdir, work / "qt", [name for kind, name in lines if kind == "qt"])
    for kind, name in lines:
        if kind in ("obj", "rt", "out"):
            listed.add(name.lower())
        if kind == "out":                       # built from the same sources, not in this version
            continue
        p = {"obj": objdir / (name + ".o"), "rt": objdir / (name + ".o"),
             "msl": work / "mslmath" / name, "qt": work / "qt" / ("qt_" + name)}[kind]
        if not p.exists():
            raise BuildError("%s lists %s, which was not built" % (objects, p.name))
        (plain if kind == "obj" else members["qt" if kind == "qt" else "rt"]).append(p)
    if target == "ce":
        ce = [objdir / (p.stem + ".o") for p in sorted((SOURCES / "cefix").glob("*.c"))]
        plain += ce
        listed |= {p.stem.lower() for p in ce}
    extra = sorted(o.name for o in objdir.glob("*.o") if o.stem.lower() not in listed)
    if extra:
        raise BuildError("objects not in %s: %s" % (objects, " ".join(extra)))
    pulls = (SOURCES / "link" / ("pull-%s.txt" % lists)).read_text().split()
    if target == "ce":
        used = {n for o in objdir.glob("*.o") for n in coff.undefined(o.read_bytes())}
        pulls = [n for n in pulls if not n.startswith("__imp_") or n in used or n[len("__imp_"):] in used]
    return plain + [mwld_library(t, work / (n + ".lib"), members[n]) for n in ("rt", "qt")], pulls


# -- 5. resources ----------------------------------------------------------------------------------
TYPE_NAME = {2: "BITMAP", 3: "ICON", 14: "GROUP_ICON"}


def mwwinrc(t, work, script, *defines):
    """WORK/<name>.res from a script of sources/rsrc; the compiler is CodeWarrior 9.3's for every version"""
    res = work / ("novaport.res" if script == "evnova.rc" else script[:-3] + ".res")
    if res.exists():
        res.unlink()
    d = [x for n in ("EVNOVA_ASSETS",) + defines for x in ("-d", n)]
    rc, msg = run_exe(t.mwwinrc, ["-cwd", "proj", "-i", winpath(SOURCES / "rsrc")] + d + ["-o", winpath(res), winpath(SOURCES / "rsrc" / script)],
                      cwd=work, env=t.env())
    if rc or not res.exists():
        raise BuildError("mwwinrc failed on %s\n%s" % (script, msg[-2000:]))
    return res


def resources(t, exe, work, target):
    """The .res files: VERSION and STRING from sources/rsrc/evnova.rc, ICON, GROUP_ICON and CHNK read out
    of the user's exe into work/rsrc/ (never stored anywhere else). CE: and CE r5's manifest, cemanifest.rc.
    1.0.6.x: and BurgerLib's own dialog, nethost.rc, whose bitmap no resource directory of the exe names."""
    nova, rev, _stamp = VERSIONS[target]
    rsrc = work / "rsrc"
    rsrc.mkdir(parents=True, exist_ok=True)
    assets = [(ty, rid, b) for ty, rid, b in pe.resources(exe) if ty not in (6, 16)]
    if sorted((str(ty), rid) for ty, rid, _b in assets) != [("14", 202), ("3", 1), ("CHNK", 950)]:
        raise BuildError("%s: not the game's resource set (ICON 1, GROUP_ICON 202, CHNK 950)" % exe)
    if rev is not None:
        assets.append((2, 4201, pe.section_bytes(exe, ".rsrc", 0x2A60, 0xA28)))
    names = ["%s_%s" % (TYPE_NAME.get(ty, ty), rid) for ty, rid, _b in assets]
    for n, (_ty, _rid, b) in zip(names, assets):
        (rsrc / (n + ".bin")).write_bytes(b)
    say("  copied from your file: %d resources, %d bytes (%s)" % (
        len(assets), sum(len(x[2]) for x in assets), ", ".join("%s: %d" % (n, len(x[2])) for n, x in zip(names, assets))))
    more = ["CEFIX"] if target == "ce" else [] if rev is None else ["NOVA_REV=%d" % rev]
    out = [mwwinrc(t, work, "evnova.rc", "NOVA_VER=%d" % nova, *more)]
    if rev is not None:
        out.append(mwwinrc(t, work, "nethost.rc"))
    return out


# -- 6. the link -----------------------------------------------------------------------------------
LIBS = ["MSL_All_x86.lib", "qtmlClient.lib", "kernel32.lib", "user32.lib", "gdi32.lib", "winmm.lib", "wsock32.lib",
        "advapi32.lib", "comctl32.lib", "shell32.lib", "version.lib", "comdlg32.lib", "iphlpapi.lib", "ole32.lib",
        "oleaut32.lib", "opengl32.lib"]


def link(t, objdir, work, out_exe, target):
    cefix, old = target == "ce", VERSIONS[target][1] is not None
    work.mkdir(parents=True, exist_ok=True)
    exe = PATHS["games"] / ("win" if target == "ce" else target) / "EV Nova.exe"
    libdirs, libs = t.libdirs + [PATHS["quicktime"]], LIBS + (["GdiPlus.lib"] if cefix else [])
    if old:                                     # its QuickTime members are in qt.lib, its MSL a file on the line
        msl = debug_msl(t, work / "msl106")
        inputs, pulls = link_order(t, objdir, work, target, PATHS["quicktime4"])
        inputs += [msl, t.libdirs[1] / "dxguid.lib"]
        libdirs, libs = [msl.parent] + t.libdirs, LIBS[2:]
    else:
        math_x87(t, work / "mslmath")
        inputs, pulls = link_order(t, objdir, work, target, PATHS["quicktime"])
    inputs = inputs + resources(t, exe, work, target)
    env = t.env83 if old else t.env
    # the import library of iconv.dll, which CE does without; the numbers are those of the DLL that the exe was linked against
    if any("libiconv" in n for n in pulls):
        lib = work / "iconv_imp.lib"
        if lib.exists():
            lib.unlink()
        lib.with_suffix(".def").write_text("LIBRARY iconv.dll\nEXPORTS\nlibiconv @1\nlibiconv_open @3\n")
        run_exe(t.mwld, ["-importlib", "-o", winpath(lib), "-name", "iconv.dll", winpath(lib.with_suffix(".def"))], env=env())
        if not lib.exists():
            raise BuildError("mwld -importlib did not write iconv_imp.lib")
        inputs.append(lib)
    rsp = work / "link.rsp"
    rsp.write_text("".join("-include %s\n" % n for n in pulls) + "".join('"%s"\n' % winpath(p) for p in inputs))
    if out_exe.exists():
        out_exe.unlink()
    say("  linking %d inputs ..." % len(inputs))
    # the originals' headers: FileAlignment 512 from 1.0.9 on, CheckSum set in 1.0.10
    header = ([] if old else ["-filealign", "512"]) + (["-checksum"] if target in ("win", "ce") else [])
    rc, log = run_exe(t.mwld, ["-subsystem", "windows", "-subsysver", "4,0"] + header + [
                               "-o", winpath(out_exe), "-map", winpath(work / "link.map"), "-maxerrors", "0",
                               "-maxwarnings", "0", "@" + winpath(rsp)],
                      env=env(MWWinx86Libraries=winlist(libdirs), MWWinx86LibraryFiles=";".join(libs)))
    (work / "link.log").write_text(log)
    undef = sorted(set(re.findall(r"Undefined symbol:\s*'([^']+)'", log)))
    if undef:
        raise BuildError("link: %d undefined symbols, first %s (log: %s)" % (len(undef), " ".join(undef[:8]), work / "link.log"))
    if rc or not out_exe.exists():
        raise BuildError("link failed (log: %s)\n%s" % (work / "link.log", log[-2000:]))
    # mwld keeps one definition of a clash, warns and exits 0. The one expected kind: a qtmlClient.lib
    # Toolbox-shim COMDAT losing to the port's own function of that name
    blocks = re.findall(r"Multiply defined section:\s*(\S+) in\s*\r?\n#\s*files ([^\r\n]*)\r?\n#\s*keeping definition in ([^\r\n]*)", log)
    bad = [b[0] for b in blocks if not ("(qtmlClient.lib)" in b[1] and re.match(r"^[A-Za-z0-9_]+\.o$", b[2].strip()))]
    if bad or len(blocks) != log.count("Multiply defined section:"):
        raise BuildError("link: a definition was silently displaced: %s (log: %s)" % (" ".join(bad) or "?", work / "link.log"))
    return exe


def differences(exe, original, linkmap):
    """The places where the exe is not the original, by the link map's names; the first is the one to look at, a moved rest follows."""
    a, b = exe.read_bytes(), original.read_bytes()
    marks = [(int(m[1], 16), m[2].strip()) for m in re.finditer(r"^([0-9a-f]{8}) [0-9a-f]{8} \S+ +(.+)$", linkmap.read_text("latin-1"), re.M)]
    marks.sort()
    found = {}
    for name, va, vsize, ptr, raw in pe.Pe(b).sections:
        for i in range(ptr, min(ptr + raw, len(a), len(b))):
            if a[i] != b[i]:
                at = 0x400000 + va + i - ptr
                n = bisect.bisect_right(marks, (at, "\xff")) - 1
                found.setdefault("%s %08x %s" % (name, marks[n][0], marks[n][1]) if n >= 0 else name, [at, 0])[1] += 1
    say("  %d bytes, the original %d; places that differ: %d" % (len(a), len(b), len(found)))
    for what, (at, count) in list(found.items())[:12]:
        say("    %s: %d bytes, the first at %08x" % (what, count, at))


def build(target, out, pin_date=True, signed=True):
    """Compile, link and finish one Windows target into OUT; returns the exe's path."""
    name = "EV Nova CE.exe" if target == "ce" else "EV Nova.exe"
    objdir, work, exe = out / "obj", out / "link", out / name
    say("  [1/3] compile" + (" (-DCEFIX, sources/cefix/ included)" if target == "ce" else ""))
    t = compile_all(objdir, target)
    say("  [2/3] link")
    original = link(t, objdir, work, exe, target)
    say("  [3/3] post-steps")
    if target == "ce":
        pe.set_large_address_aware(exe)      # CE links with --large-address-aware for its 2,040 MB pool
    if pin_date:
        pe.set_stamp(exe, VERSIONS[target][2])           # mwld writes the link time; the original's date instead
    if signed and target == "win":
        say("  copied from your file: the signature, %d bytes" % pe.copy_signature(exe, original))      # the older ones have none
    if target != "ce" and pin_date and exe.read_bytes() != original.read_bytes():
        differences(exe, original, work / "link.map")
    return exe
