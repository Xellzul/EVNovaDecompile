"""The steps from sources/ to EV Nova.exe:
  1. compile every sources/**/*.c, each library with its own compiler and command line (LINES)
  2. the one member of CodeWarrior's C library that the exe has in another form (math_x87)
  3. Apple's QuickTime client library: the members that lie between our objects (qt_members)
  4. the link order: sources/link/objects.txt and pull.txt (link_order)
  5. the resources: evnova.rc, and the icons out of your copy of the game (resources)
  6. the link, then the date and the signature of the original (build)
"""
import bisect
import concurrent.futures
import re
import shutil
import struct

from . import coff, pe
from .host import JOBS, PATHS, REPO, BuildError, exe_env, run_exe, say, winlist, winpath

SOURCES = REPO / "sources"
LINK = SOURCES / "link"
STAMP = 0x449CBBC3                               # the date in the original's header: 2006-06-24

# -- the command lines -----------------------------------------------------------------------------
# mwcc is CodeWarrior for Windows 9.3's compiler, 3.2.4 build 418; mwccsym2 is CodeWarrior for Symbian's, 2.4.7 build 335,
# with which Ambrosia built its libraries.
MWCC, MWCCSYM2 = "mwcc", "mwccsym2"
GAME = MWCC, "-opt level=4,intrinsics -enum min -Cpp_exceptions off -D_MSL_USE_INLINE=0 -lang c++ -bool off"
BURGER = MWCC, "-opt level=4,intrinsics,noieeefp -inline auto -align 4 -Cpp_exceptions off -proc pentium4 -lang c++ -bool off -str pool"
AMBROSIA = MWCCSYM2, "-opt level=2,intrinsics,space -enum min -align 8 -Cpp_exceptions off"
SOUND = MWCCSYM2, "-opt level=2,speed -enum min -align 8 -Cpp_exceptions off"
DRAWING = MWCCSYM2, "-opt level=2,space -enum min -align 8 -Cpp_exceptions off"
GLOBALS = MWCC, "-opt level=4,intrinsics -enum min -Cpp_exceptions off -D_MSL_USE_INLINE=0 -lang c++ -bool off"
PUBLIC = MWCCSYM2, "-opt level=2,intrinsics,space -inline auto,deferred -enum min -align 8 -Cpp_exceptions off"
PNG = MWCCSYM2, "-opt level=2,intrinsics,space -inline auto,deferred -g -Cpp_exceptions off"
REGISTRATION = MWCCSYM2, "-opt level=2,speed -inline auto,deferred -enum min -align 8 -Cpp_exceptions off"
REGGIE = MWCCSYM2, "-opt level=2,intrinsics,space -inline auto,deferred -enum min -align 8 -g -Cpp_exceptions off"

# a folder's line, and the files of it that have another one
LINES = {
    "engine": GAME, "port": GAME, "spriteworld": GAME, "burgerlib": BURGER, "libvorbis": BURGER,
    "ambrosia": AMBROSIA, "regex": AMBROSIA, "zlib": PUBLIC, "libjpeg": PUBLIC, "libpng": PNG, "registration": REGISTRATION,
    "link": GLOBALS,
    "atadpcm.c": SOUND, "atieee.c": SOUND, "atsnddrv.c": SOUND, "atsound.c": SOUND,
    "dt_common.c": DRAWING, "dt_draw.c": DRAWING, "dt_print.c": DRAWING, "dt_win.c": DRAWING,
    "crt4.c": PUBLIC, "atzstream.c": REGGIE, "reggie.c": REGGIE,
}
INCLUDED = ["regex/engine.c"]                    # parts of another file


class Tools:
    """The Windows toolchain."""

    def __init__(self):
        cw = self.cw = PATHS["codewarrior"]
        cli = cw / "Other Metrowerks Tools" / "Command Line Tools"
        self.mwcc, self.mwld, self.mwwinrc = cli / "mwcc.exe", cli / "mwld.exe", cli / "mwwinrc.exe"
        self.mwccsym2 = PATHS["symbian"] / "Other_Metrowerks_Tools" / "Command Line Tools" / "mwccsym2.exe"
        self.dlls = [cw / "Bin", PATHS["symbian"] / "bin"]     # the licence managers: lmgr8c.dll, lmgr326b.dll
        self.license = PATHS["license"]
        self.includes = [cw / p for p in (
            "MSL/MSL_C/MSL_Common/Include", "MSL/MSL_C/MSL_Win32/Include", "MSL/MSL_C/MSL_X86",
            "MSL/MSL_C++/MSL_Common/Include", "MSL/MSL_Extras/MSL_Common/Include", "MSL/MSL_Extras/MSL_Win32/Include",
            "Win32-x86 Support/Headers/Win32 SDK", "Win32-x86 Support/Headers/Precompiled Headers",
            "Win32-x86 Support/Headers/Prefix Files", "Win32-x86 Support/Headers/VCPP Headers",
            "Win32-x86 Support/Headers/Alloca", "Win32-x86 Support/Headers/Intrinsics", "MSL/MSL_C++/MSL_Precompiled_Headers")]
        # Ambrosia's libraries were built against the C library of 2001, which CodeWarrior for Symbian OS 3.0 still has
        msl = PATHS["symbian3"] / "Symbian_Support" / "MSL"
        self.includes_sym = [msl / p for p in (
            "MSL_C/MSL_Common/include", "MSL_C/MSL_Win32/include", "MSL_C/MSL_x86", "MSL_CPP/MSL_Common/include")] + \
            [cw / p for p in ("Win32-x86 Support/Headers/Win32 SDK", "Win32-x86 Support/Headers/Prefix Files",
                              "Win32-x86 Support/Headers/VCPP Headers")]
        self.libdirs = [cw / p for p in (
            "Win32-x86 Support/Libraries/Runtime/Libs", "Win32-x86 Support/Libraries/Win32 SDK",
            "MSL/MSL_C/MSL_Win32/Lib/x86", "MSL/MSL_C++/MSL_Win32/Lib/x86", "MSL/MSL_Extras/MSL_Win32/Lib/x86")]

    def env(self, **more):
        base = dict(LM_LICENSE_FILE=winpath(self.license), METROWKS_LICENSE_FILE=winpath(self.license),
                    MWCWinx86Includes=winlist(self.includes), MWCSym2Includes=winlist(self.includes_sym))
        base.update(more)
        return exe_env(self.dlls, **base)


# -- 1. compile ------------------------------------------------------------------------------------
def source_files():
    out = [p for p in sorted(SOURCES.rglob("*.c")) if p.relative_to(SOURCES).as_posix() not in INCLUDED]
    stems = {}
    for p in out:                                # the objects lie in one folder
        if stems.setdefault(p.stem.lower(), p) != p:
            raise BuildError("two sources with the same name: %s, %s" % (stems[p.stem.lower()], p))
    return out


def compile_one(t, src, objdir):
    cc, line = LINES.get(src.name) or LINES[src.parent.name]
    flags = line.split() + [x for d in sorted(p for p in SOURCES.iterdir() if p.is_dir()) for x in ("-i", winpath(d))]
    if cc == MWCCSYM2:
        flags.append("-D_MSL_TRUE=1")            # a macro of that C library's cerrno, missing in its ansi_parms.h
    obj = objdir / (src.stem + ".o")
    if obj.exists():
        obj.unlink()
    rc, msg = run_exe(getattr(t, cc), ["-c"] + flags + ["-o", winpath(obj), winpath(src)], env=t.env())
    if rc or not obj.exists():
        if obj.exists():
            obj.unlink()                         # an old object would link as if current
        raise BuildError("compile failed: %s\n%s" % (src.relative_to(REPO), msg[:3000]))


def compile_all(t, objdir):
    objdir.mkdir(parents=True, exist_ok=True)
    for old in objdir.glob("*.o"):
        old.unlink()
    srcs = source_files()
    say("  compiling %d files (%d at a time) ..." % (len(srcs), JOBS))
    with concurrent.futures.ThreadPoolExecutor(JOBS) as ex:
        for f in [ex.submit(compile_one, t, s, objdir) for s in srcs]:
            f.result()


# -- 2. math_x87 -----------------------------------------------------------------------------------
def math_x87(t, outdir):
    """The C library's math_x87.obj, compiled from its own source with one constant spelled longer: this build of mwcc rounds
    cbrt's 0.1950252994681516 to 0x58 in the last byte, the exe has 0x57. The library was built by another one."""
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
    # the library's member lacks linker directives: with that section empty mwld passes over it
    b = bytearray(obj.read_bytes())
    nsec, _ts, _symp, _nsym, opt = struct.unpack_from("<HIIIH", b, 2)
    for k in range(nsec):
        o = 20 + opt + 40 * k
        if bytes(b[o:o + 8]).rstrip(b"\0") == b".drectve":
            raw, ptr = struct.unpack_from("<II", b, o + 16)
            b[ptr:ptr + raw] = b"\0" * raw
            struct.pack_into("<I", b, o + 16, 0)
    obj.write_bytes(bytes(b))


# -- 3. the QuickTime client library ---------------------------------------------------------------
def qt_members(qtlib, objdir, outdir):
    """The members of qtmlClient.lib that qtmembers.tsv lists, as qt_<member>. A function that the port has under the same name
    is renamed in them: the exe holds both."""
    lib = {}
    for name, body in coff.members(qtlib / "qtmlClient.lib"):
        lib.setdefault(name, []).append(body)
    ours = set()
    for o in objdir.glob("*.o"):
        ours |= coff.defined(o.read_bytes())
    outdir.mkdir(parents=True, exist_ok=True)
    for line in (LINK / "qtmembers.tsv").read_text().splitlines():
        if not line or line.startswith("#"):
            continue
        name, renamed = (line.split("\t") + [""])[:2]
        if len(lib.get(name, [])) != 1:
            raise BuildError("qtmlClient.lib: %d members named %s" % (len(lib.get(name, [])), name))
        b = lib[name][0]
        names = dict(p.split("=") for p in renamed.split(",")) if renamed else {}
        names.update({n: "_qtml" + n for n in coff.defined(b) & ours if n not in names})
        (outdir / ("qt_" + name)).write_bytes(coff.rename(b, names) if names else b)


# -- 4. the link order -----------------------------------------------------------------------------
def library(t, lib, members):
    rsp = lib.with_suffix(".rsp")
    rsp.write_text("".join('"%s"\n' % winpath(m) for m in members))
    if lib.exists():
        lib.unlink()
    _rc, msg = run_exe(t.mwld, ["-library", "-nostdlib", "-o", winpath(lib), "@" + winpath(rsp)], env=t.env())
    if not lib.exists():
        raise BuildError("mwld -library did not write %s\n%s" % (lib.name, msg[-2000:]))
    return lib


def link_order(t, objdir, work):
    """objects.txt: `obj' an object on the command line, `rt', `msl' and `qt' a member of the two libraries behind them.
    pull.txt: the names that take the members out of the libraries, in the exe's order."""
    objects, members, listed = [], {"rt": [], "qt": []}, set()
    for line in (LINK / "objects.txt").read_text().split("\n"):
        if not line:
            continue
        kind, name = line.split(" ", 1)
        p = {"obj": objdir / (name + ".o"), "rt": objdir / (name + ".o"),
             "msl": work / "mslmath" / name, "qt": work / "qt" / ("qt_" + name)}[kind]
        if not p.exists():
            raise BuildError("objects.txt lists %s, which was not built" % p.name)
        listed.add(p)
        (objects if kind == "obj" else members["qt" if kind == "qt" else "rt"]).append(p)
    extra = sorted(o.name for o in objdir.glob("*.o") if o not in listed)
    if extra:
        raise BuildError("objects not in objects.txt: %s" % " ".join(extra))
    pulls = (LINK / "pull.txt").read_text().split()
    return objects + [library(t, work / "rt.lib", members["rt"]), library(t, work / "qt.lib", members["qt"])], pulls


# -- 5. resources ----------------------------------------------------------------------------------
def resources(t, exe, work):
    """evnova.rc with the icon, its group and the CHNK resource of your EV Nova.exe, which are read into work/rsrc/."""
    rsrc = work / "rsrc"
    rsrc.mkdir(parents=True, exist_ok=True)
    kept = {(3, 1): "ICON_1.bin", (14, 202): "GROUP_ICON_202.bin", ("CHNK", 950): "CHNK_950.bin"}
    found = {(ty, rid): b for ty, rid, b in pe.resources(exe)}
    for key, name in kept.items():
        if key not in found:
            raise BuildError("%s has no resource %s %s" % ((exe,) + key))
        (rsrc / name).write_bytes(found[key])
    res = work / "evnova.res"
    if res.exists():
        res.unlink()
    rc, msg = run_exe(t.mwwinrc, ["-cwd", "proj", "-i", winpath(SOURCES / "rsrc"), "-o", winpath(res), winpath(SOURCES / "rsrc" / "evnova.rc")],
                      cwd=work, env=t.env())
    if rc or not res.exists():
        raise BuildError("mwwinrc failed on evnova.rc\n%s" % msg[-2000:])
    return res


# -- 6. the link -----------------------------------------------------------------------------------
LIBS = ["MSL_All_x86.lib", "qtmlClient.lib", "kernel32.lib", "user32.lib", "gdi32.lib", "winmm.lib", "wsock32.lib",
        "advapi32.lib", "comctl32.lib", "shell32.lib", "version.lib", "comdlg32.lib", "iphlpapi.lib", "ole32.lib",
        "oleaut32.lib", "opengl32.lib"]


def link(t, objdir, work, out_exe, original):
    work.mkdir(parents=True, exist_ok=True)
    qtlib = PATHS["quicktime"]
    math_x87(t, work / "mslmath")
    qt_members(qtlib, objdir, work / "qt")
    inputs, pulls = link_order(t, objdir, work)
    inputs.append(resources(t, original, work))
    iconv = work / "iconv_imp.lib"               # the import library of the game's iconv.dll is lost: made here
    if iconv.exists():
        iconv.unlink()
    run_exe(t.mwld, ["-importlib", "-o", winpath(iconv), "-name", "iconv.dll", winpath(LINK / "iconv.def")], env=t.env())
    if not iconv.exists():
        raise BuildError("mwld -importlib did not write iconv_imp.lib")
    inputs.append(iconv)
    rsp = work / "link.rsp"
    rsp.write_text("".join("-include %s\n" % n for n in pulls) + "".join('"%s"\n' % winpath(p) for p in inputs))
    if out_exe.exists():
        out_exe.unlink()
    say("  linking %d inputs ..." % len(inputs))
    rc, log = run_exe(t.mwld, ["-subsystem", "windows", "-subsysver", "4,0", "-filealign", "512", "-checksum",
                               "-o", winpath(out_exe), "-map", winpath(work / "link.map"), "-maxerrors", "0",
                               "-maxwarnings", "0", "@" + winpath(rsp)],
                      env=t.env(MWWinx86Libraries=winlist(t.libdirs + [qtlib]), MWWinx86LibraryFiles=";".join(LIBS)))
    (work / "link.log").write_text(log)
    undef = sorted(set(re.findall(r"Undefined symbol:\s*'([^']+)'", log)))
    if undef:
        raise BuildError("link: %d undefined symbols, first %s (log: %s)" % (len(undef), " ".join(undef[:8]), work / "link.log"))
    if rc or not out_exe.exists():
        raise BuildError("link failed (log: %s)\n%s" % (work / "link.log", log[-2000:]))
    # mwld warns when a name is defined twice, keeps the first and goes on. Expected only where the port has a function of
    # QuickTime's library under the same name
    blocks = re.findall(r"Multiply defined section:\s*(\S+) in\s*\r?\n#\s*files ([^\r\n]*)\r?\n#\s*keeping definition in ([^\r\n]*)", log)
    bad = [b[0] for b in blocks if not ("(qtmlClient.lib)" in b[1] and re.match(r"^[A-Za-z0-9_]+\.o$", b[2].strip()))]
    if bad or len(blocks) != log.count("Multiply defined section:"):
        raise BuildError("link: defined twice: %s (log: %s)" % (" ".join(bad) or "?", work / "link.log"))


def differences(exe, original, linkmap):
    """The places where the exe differs from the original, by the link map's names. Look at the first: a moved rest follows it."""
    a, b = exe.read_bytes(), original.read_bytes()
    marks = [(int(m[1], 16), m[2].strip()) for m in re.finditer(r"^([0-9a-f]{8}) [0-9a-f]{8} \S+ +(.+)$", linkmap.read_text("latin-1"), re.M)]
    marks.sort()
    found = {}
    for name, va, _vsize, ptr, raw in pe.Pe(b).sections:
        for i in range(ptr, min(ptr + raw, len(a), len(b))):
            if a[i] != b[i]:
                at = 0x400000 + va + i - ptr
                n = bisect.bisect_right(marks, (at, "\xff")) - 1
                found.setdefault("%s %08x %s" % (name, marks[n][0], marks[n][1]) if n >= 0 else name, [at, 0])[1] += 1
    say("  %d bytes, the original %d; places that differ: %d" % (len(a), len(b), len(found)))
    for what, (at, count) in list(found.items())[:12]:
        say("    %s: %d bytes, the first at %08x" % (what, count, at))


def build(out):
    """Compile, link and finish the exe in the folder OUT; returns its path and the original's."""
    exe, original = out / "EV Nova.exe", PATHS["game"] / "EV Nova.exe"
    t = Tools()
    compile_all(t, out / "obj")
    finish(t, out, exe, original)
    return exe, original


def finish(t, out, exe, original):
    """Everything after the compile."""
    link(t, out / "obj", out / "link", exe, original)
    pe.set_stamp(exe, STAMP)                     # mwld writes the time of the link
    pe.copy_signature(exe, original)             # Ambrosia's; it is valid for the same bytes only
    if exe.read_bytes() != original.read_bytes():
        differences(exe, original, out / "link" / "link.map")
