"""The data fork of EV Nova for classic Mac OS, 1.0.0 to 1.0.10 (mac68k.py builds the resource fork): four PEF containers, Classic,
Carbon, the display library RezLib and the start fragment FATCarbon. VERSIONS says how the nine differ.

  compile  the stock Mac compiler plugins under mwppcemu.py (Unicorn): MW C/C++ PPC 2.4.1 b0160 for the
           game, 2.4.6 b222 for the libraries (2.4.5 b199 for four objects of the oldest versions), 2.4.1 b0167 for RezLib,
           each library on its own flag line
  link     MWLinkPPC (Pro 6) per fragment, objects in sources/mac/link/objects-FRAG[-VERSION].txt order, import
           libraries as sources/mac/link/imports-FRAG[-VERSION].tsv names them
  fork     the four containers on 16-byte boundaries; the link dates set to the original's
"""
import concurrent.futures
import re
import shutil
import struct
import sys
import tempfile
from pathlib import Path

from .host import JOBS, PATHS, REPO, BuildError, exe_env, run, run_exe, say, winpath

SOURCES = REPO / "sources"
LINKDIR = SOURCES / "mac" / "link"
FRAGS = ("classic", "carbon")
FRAGNAME = {"classic": "EV Nova.ppc", "carbon": "EV Nova.carbon"}
PREFIX = {"classic": "EVNovaClassic.h", "carbon": "EVNovaCarbon.h"}

# target: NOVA_VER; the three header dates, seconds since 1904 (Classic, Carbon, FATCarbon); the folders of its zlib and libpng and of the
# zlib.h its libpng sees; what replaces 1.0.10's unit names. `debug`: the fragment whose libraries are an unoptimised build.
# `leftover`: the ten bytes between the last two containers, stale memory of the tool
# that put the file together; zeros where none is named.
Z114 = dict(zlib="zlib114", png="libpng121", units={"z123_": "z114_", "z121_": "z114_", "png128_": "png121_", "png125_": "png121_"})
VERSIONS = {
    "mac1010": dict(ver="1.0.10", num=10010, stamps=(0xC072E772, 0xC072E834, 0xC072E835), zlib="zlib", png="libpng", units={}),
    "mac109": dict(ver="1.0.9", num=10009, stamps=(0xBFB2660E, 0xBFB26614, 0xBFB26615), zlib="zlib121", png="libpng", png_zlib="zlib", units={"z123_": "z121_"}),
    "mac108": dict(ver="1.0.8", num=10008, stamps=(0xBCA9E991, 0xBCA9EA05, 0xBCA9EA08), leftover=b"potfreq=-1", zlib="zlib121", png="libpng125",
                   units={"z123_": "z121_", "png128_": "png125_"}),
    "mac106": dict(Z114, ver="1.0.6", num=10006, stamps=(0xBB151862, 0xBB1518E6, 0xBB1518E8)),
    "mac104": dict(Z114, ver="1.0.4", num=10004, stamps=(0xBA8FF2CC, 0xBA8FF34B, 0xBA8FF34D), leftover=bytes.fromhex("024a04fd004300000258")),
    "mac103": dict(Z114, ver="1.0.3", num=10003, stamps=(0xBA1C084D, 0xBA1C08BC, 0xBA1C08BF), leftover=b"18=0.00000"),
    "mac102": dict(Z114, ver="1.0.2", num=10002, stamps=(0xB98EE652, 0xB98EE6D1, 0xB98EE6D3), leftover=bytes.fromhex("00f203b70038000000f8")),
    "mac101": dict(Z114, ver="1.0.1", num=10001, stamps=(0xB9216A84, 0xB9216B03, 0xB9216B05), leftover=bytes.fromhex("000000010012582c0000")),
    "mac100": dict(Z114, ver="1.0.0", num=10000, stamps=(0xB8B15397, 0xB8B15415, 0xB8B15418), debug="carbon"),
}

# The game's line (b0160) and each library's (b222). A library is a file of sources/runtime or
# sources/mac/<lib> whose name its pattern matches.
GAME = "-dialect c -opt level=2,noschedule,peephole -enum min -nomapcr -Cpp_exceptions off -sym on -inline auto"
BARE = ("zlib", "zlib121", "zlib114", "libpng", "libpng125", "libpng121", "libjpeg")      # public library text: no game prefix
LIB_DIRS = BARE + ("runtime", "at", "morefiles")
L4D = "-dialect c -opt level=4,schedule,peephole -inline auto,deferred -enum min -nomapcr -Cpp_exceptions off"
L4 = "-dialect c -opt level=4,schedule,peephole -enum min -nomapcr -Cpp_exceptions off"
L2 = "-dialect c -opt level=2,schedule,peephole -enum min -nomapcr -Cpp_exceptions off"
LIBS = [        # (its files, its line, how 1.0.0's debug build has it: see debug_line)
    (r"^j(?!pegcrt)", L4D, "nopeephole"),                                             # libjpeg
    (r"^z1(14|2[13])_", L4D, "nopeephole"),                                           # zlib
    (r"^png12[158]_", L4D, "nopeephole"),                                             # libpng
    (r"^(reggie|atzstream)\.c$", L2.replace("peephole", "peephole -inline auto,deferred"), "nopeephole"),   # REGGIE
    (r"^(file_tool|ft_common|ft_buffer|ft_chunk|ft_mac)\.c$",
     L4.replace("schedule", "noschedule"), "peephole"),                               # FileTool
    (r"^(atsound|atsnddrvmac|atadpcm|atieee|CarbonSndPlayDB)\.c$", L4.replace("-opt", "-proc 750 -opt"), None),  # SoundTool
    (r"^(MoreFiles|MoreFilesExtras|Search)\.c$", L2, "nopeephole"),                   # MoreFiles
    (r"^(reg_tool_3|rt3_common|rt3nag|rt3_superuser)\.c$", L4D, "nopeephole"),         # RT3
    # AmbrosiaTools: the Draw Tool's own files, then the others
    (r"^(dt_common|dt_bmp|dt_draw|dt_gif|dt_jpeg|dt_pict|dt_png|dt_ppat|dt_print|dt_types|dt_mac|dt_tga)\.c$", L4, "peephole"),
    (r"^(itatsuimac|itatsuportmac|it_page|it_parse|convertutf|atvideomac|atvideodevmac|atvideoplatmac|atomic|it__frame|"
     r"it__popup|it__border|parse_tool|atcharset|hashtable|"
     r"strings|atsndrate|atutf162|atnetaddr|atnetsock|atnet|atnetinfo|atnetstack|atnetdispatch|atnettcp|atnettcpstack|"
     r"atnettcpresolver|atnettcpdatagram|atnetalkstack|atnetalkresolver|atnetatalk|atnetotresolver|atnetotdatagram|"
     r"atnetotstream|atnetotstack|it_common|input_tool|it__button|it__text|system|itindexmac|"
     r"atcritmac|timers|threads|it_item|memory|queues|it_view)\.c$", L4, "nopeephole"),
]
# four library objects of the oldest versions are the 2.4.5 b199 compiler's (Research/compiler-bracket-1010.md section 13)
B199 = {("mac100", "Search"), ("mac104", "Search"), ("mac106", "Search"), ("mac101", "Search"),
        ("mac101", "atvideomac"), ("mac101", "atvideodevmac"), ("mac101", "atvideoplatmac")}
IN_REG_TOOL = ("rt3nag", "rt3_common")      # up to 1.0.3 reg_tool_3.c includes their text; the shared lists still name them


class Setup:
    def __init__(self, out, target):
        self.out, self.target, self.v = out, target, VERSIONS[target]
        self.b0160, self.b222, self.b199 = (PATHS["plugin_" + b] for b in ("b0160", "b222", "b199"))
        self.b0167 = PATHS["plugin_b0167"]
        self.mwlinkppc = PATHS["pro6_tools"] / "MWLinkPPC.exe"
        self.pro63, self.pro6, self.pro7 = (PATHS[k] for k in ("pro63", "pro6", "pro7"))
        self.ic_sdk, self.carbonlib_sdk = PATHS["ic_sdk"], PATHS["carbonlib_sdk"]
        self.carbonlib131_sdk = PATHS["carbonlib131_sdk"]
        self.ui = self.pro63 / "MacOS Support" / "Universal" / "Interfaces" / "CIncludes"
        self.msl = [self.pro63 / "MSL" / p for p in ("MSL_C/MSL_Common/Include", "MSL_C/MSL_MacOS/Include",
                                                    "MSL_Extras/MSL_Common/Include", "MSL_Extras/MSL_MacOS/Include")]
        license_ = self.pro6 / "license.dat"
        self.link_env = exe_env([self.pro6 / "Bin"], LM_LICENSE_FILE=winpath(license_),
                                METROWKS_LICENSE_FILE=winpath(license_), MWCIncludes="")
        self.fork = PATHS["games"] / target / "EV Nova"
        self.rsrc = PATHS["games"] / target / ".rsrc" / "EV Nova"


# -- compile ---------------------------------------------------------------------------------------
def units(s):
    """{name: source} of all that a list of the version's links may name"""
    v, mac = s.v, SOURCES / "mac"
    found = [f for d in ("tu", "tu68k", "port", v["zlib"], v["png"], "libjpeg", "at", "morefiles") for f in (mac / d).glob("*.c")]
    found += (SOURCES / "runtime").glob("*.c")
    found += [mac / "zlib" / "z123_zlibcrt.c", mac / "libpng" / "png128_pngcrt.c"]        # the private runtime, one text for all versions
    return {f.stem: f for f in found if v["num"] > 10003 or f.stem not in IN_REG_TOOL}


def is_lib(f):
    return f.parent.name in LIB_DIRS and any(re.search(rx, f.name) for rx, _l, _d in LIBS)


def plugin_for(s, f):
    return s.b199 if (s.target, f.stem) in B199 else s.b222 if is_lib(f) else s.b0160


def debug_line(line, peephole):
    """1.0.0's Carbon libraries: level 0, traceback tables, the checks report."""
    return re.sub(r"-opt \S+( -inline \S+)?", "-opt level=0,noschedule,%s -tb on -DAT_DEBUG" % peephole, line)


def flag_line(s, f, frag):
    if f.parent.name in LIB_DIRS:
        for rx, line, debug in LIBS:
            if re.search(rx, f.name):
                if debug and s.v.get("debug") == frag:
                    line = debug_line(line, debug)
                return line + (" -DNOVA_VER=%d" % s.v["num"] if re.match(r"j|z1|png1", f.name) else "")     # a bare one has no prefix to hold it
    return GAME


def includes_for(s, f):
    t, zlib, png = SOURCES, SOURCES / "mac" / s.v["zlib"], SOURCES / "mac" / s.v["png"]
    if f.parent.name in BARE:
        return [f.parent, t / "mac" / s.v.get("png_zlib", s.v["zlib"]) if f.name.startswith("png") else zlib] + s.msl + [s.ui]
    common = [t / "include", t / "mac" / "include", t / "mac" / "rt3"] + s.msl + [s.ui]
    if f.name == "dt_png.c":                        # it calls this version's libpng; the tree's png.h is win's 1.2.7
        return [png, zlib] + common
    if f.name in ("memory.c", "atzstream.c"):      # they hand their zlib's ZLIB_VERSION on
        return [zlib] + common
    return common


def mwcppc(plugin, args, cwd):
    """One run of the Mac compiler plugin under the emulator."""
    emu = Path(__file__).resolve().parent / "mwppcemu.py"
    return run([sys.executable, emu, "--plugin", plugin] + list(args), cwd=cwd, timeout=1800)


def prefix(s, frag, plugin):
    """The options for the fragment's prefix header, which with everything it includes is compiled anew in front of each unit"""
    text = s.out / ("prefix-%s.h" % frag)
    text.write_text("#define NOVA_VER %d\n#include <%s>\n" % (s.v["num"], PREFIX[frag]))
    dirs = [SOURCES / "mac" / "pef", s.ui] + ([SOURCES / "mac" / "include"] if plugin != s.b0160 else []) + s.msl
    return ["-prefix", text] + [x for d in dirs for x in ("-isys", d)]


def compile_one(s, f, frag, obj):
    args = ["-o", obj] + flag_line(s, f, frag).split()
    for d in includes_for(s, f) + [f.parent]:
        args += ["-i", d]
    plugin = plugin_for(s, f)
    if f.parent.name not in BARE:
        args += prefix(s, frag, plugin)
    with tempfile.TemporaryDirectory() as tmp:
        rc, msg = mwcppc(plugin, args + [f], tmp)
    if rc or not obj.exists():
        raise BuildError("compile failed: %s\n%s" % (f.name, msg[-3000:]))
    obj.write_bytes(source_path(obj.read_bytes(), winpath(f)))


def source_path(obj, path):
    """The object with its MWOB wrapper naming the source as PATH. MWLinkPPC parses that name as a Windows path
    and stops on a Unix one, so it is written as Wine shows the file. The PEF never holds it."""
    hdr = struct.unpack_from(">10I", obj, 8)
    base, body = obj[0x30:hdr[7]], obj[hdr[8]:hdr[8] + hdr[9]]
    full = path.encode("mac_roman", "replace") + b"\0"
    doff = (0x30 + len(base) + len(full) + 3) & ~3
    return (b"MWOBPPC " + struct.pack(">10I", *(hdr[:7] + (0x30 + len(base), doff, hdr[9]))) + base + full +
            bytes(doff - 0x30 - len(base) - len(full)) + body)


def link_table(s, name, ext):
    """sources/mac/link/NAME-VERSION.EXT: the version's own, else the nearest later version's, else the shared one."""
    for v in sorted((v for v in VERSIONS.values() if s.v["num"] <= v["num"] < 10010), key=lambda v: v["num"]):
        p = LINKDIR / ("%s-%s.%s" % (name, v["ver"], ext))
        if p.exists():
            return p
    return LINKDIR / ("%s.%s" % (name, ext))


def link_list(s, frag):
    """[(kind, value)] of the fragment's link in order, FRAG `68k' for the program of the resource fork: `obj` the source of an object,
    `lib` a static library, `seg` a segment. A unit that this version has no text of is left out, and the link tells."""
    have, out = units(s), []
    for line in link_table(s, "objects-" + frag, "txt").read_text(encoding="latin-1").splitlines():
        kind, name = line.split(" ", 1)
        if kind == "obj":
            name = next((b + name[len(a):] for a, b in s.v["units"].items() if name.startswith(a) and b + name[len(a):] in have), name)
        if kind != "not" and (kind != "obj" or name in have):
            out.append((kind, have[name] if kind == "obj" else name))
    return out


def compile_all(s):
    todo = []
    for frag in FRAGS:
        objdir = s.out / "obj" / frag
        objdir.mkdir(parents=True, exist_ok=True)
        todo += [(f, frag, objdir / (f.stem + ".o")) for kind, f in link_list(s, frag) if kind == "obj"]
    say("  compiling %d units under the emulator (%d at a time) ..." % (len(todo), JOBS))
    with concurrent.futures.ThreadPoolExecutor(JOBS) as ex:
        work = [ex.submit(compile_one, s, *x) for x in todo]
        for n, w in enumerate(concurrent.futures.as_completed(work), 1):
            w.result()
            if n % 50 == 0:
                say("    %d of %d" % (n, len(todo)))


# -- link ------------------------------------------------------------------------------------------
def pef_hash(name):
    """The PEF export hash: a signed 32-bit running value, the name length in the high half."""
    v = 0
    for c in name.encode("latin-1"):
        v = (((v << 1) - (v >> 16)) ^ c) & 0xFFFFFFFF
        v -= (v & 0x80000000) << 1
    return ((len(name) << 16) | ((v ^ (v >> 16)) & 0xFFFF)) & 0xFFFFFFFF


def gen_stub(path, names):
    """A stub library: a PEF whose loader section exports NAMES [(name, class)] in that order."""
    strs, keys, syms = b"", [], []
    for n, c in names:
        keys.append(pef_hash(n))
        syms.append(struct.pack(">IIh", ((c & 0xF) << 24) | len(strs), 0, -2))
        strs += n.encode("latin-1")
    strs += b"\0" * (-len(strs) % 4)
    ld = struct.pack(">iIiIiIIIIIIIII", -1, 0, -1, 0, -1, 0, 0, 0, 0, 56, 56, 56 + len(strs), 0, len(names)) + strs
    ld += struct.pack(">I", len(names) << 18) + b"".join(struct.pack(">I", k) for k in keys) + b"".join(syms)
    head = b"Joy!peffpwpc" + struct.pack(">IIIIIHHI", 1, 0, 0, 0, 0, 1, 0, 0)
    head += struct.pack(">iIIIIIBBBB", -1, 0, 0, 0, len(ld), 80, 4, 1, 0, 0)
    path.write_bytes(head + bytes(80 - len(head)) + ld)


def import_libraries(s, frag, work):
    """MWLinkPPC tokens for the fragment's import libraries, in its library-table order."""
    tabs = []
    for line in link_table(s, "imports-" + frag, "tsv").read_text(encoding="latin-1").splitlines():
        f = line.split("\t")
        if f[0] == "lib":
            tabs.append((f[1], int(f[2], 16), f[3]))
    installs = {"cw-pro6": s.pro6, "cw-pro63": s.pro63, "ic-sdk-2.0.2": s.ic_sdk, "carbonlib-sdk-1.4": s.carbonlib_sdk}
    toks, named = [], set()
    for name, opts, src in tabs:
        kind, file_ = src.split(":", 1)
        if kind == "fork":                       # a library of the application's own
            path = s.out / "link" / file_.lower() / file_
        else:
            path = installs[kind] / "MacOS Support" / "Universal" / "Libraries" / "StubLibraries" / file_
            if not path.exists():
                raise BuildError("no stub library %s for %s" % (path, name))
        if path not in named:
            toks += (["-wi"] if opts & 0x40 else []) + (["-ib"] if opts & 0x80 else []) + [winpath(path)]
            named.add(path)
    return toks


def link(s, frag):
    work = s.out / "link" / frag
    shutil.rmtree(work, ignore_errors=True)
    work.mkdir(parents=True)
    libdirs = [s.pro63 / "MSL" / "MSL_C" / "MSL_MacOS" / "Lib" / "PPC",
               s.pro63 / "MacOS Support" / "Libraries" / "Runtime" / "Runtime PPC" / "Libs",
               s.pro63 / "MacOS Support" / "Universal" / "Libraries" / "PPCLibraries",
               s.pro6 / "MacOS Support" / "OpenTransport" / "Open Tpt Client Developer" / "PPC Debug Libraries"]
    inputs = []
    for kind, name in link_list(s, frag):
        if kind == "obj":
            inputs.append(s.out / "obj" / frag / (name.stem + ".o"))
        elif kind == "lib":
            hit = [d / name for d in libdirs if (d / name).exists()]
            if not hit:
                raise BuildError("static library %s not found under [macppc] pro63/pro6" % name)
            inputs.append(hit[0])
    args = ["-nodefaults", "-msgstyle", "gcc", "-xm", "a", "-macbinary", "off", "-o", "out.ppc", "-map", "out.map",
            "-m", "__start", "-fragname", FRAGNAME[frag], "-multidefs"]
    args += [winpath(p) for p in inputs] + import_libraries(s, frag, work)
    rc, log = run_exe(s.mwlinkppc, args, cwd=work, env=s.link_env, timeout=600)
    (work / "link.log").write_text(log)
    undef = sorted(set(re.findall(r"undefined '([^']+)'", log)))
    if undef:
        raise BuildError("%s link: %d undefined names, first %s" % (frag, len(undef), " ".join(undef[:8])))
    if not (work / "out.ppc").exists():
        raise BuildError("%s link wrote nothing (log: %s)\n%s" % (frag, work / "link.log", log[-2000:]))
    return (work / "out.ppc").read_bytes()


# -- the start fragment ----------------------------------------------------------------------------
# FATCarbon opens the Classic or the Carbon fragment through the GetSharedLibrary of whichever of three libraries is there. The link knows
# a name once: until it is done two of the three have names of their own, of the same length.
FAT_LINE = "-dialect c -opt level=4 -enum min -nomapcr -Cpp_exceptions off -pragma function_align=4"
FAT_IMPORTS = [("CodeFragmentMgr", ["GetSharedLibrary"]), ("CarbonCore.vlib", ["GetSharedLibCore"]),
               ("CFMPriv_CarbonCore", ["GetSharedLibPriv", "CloseConnection"])]
RENAMED = (b"GetSharedLibCore", b"GetSharedLibPriv")
TVECTOR = 2         # the import class of a function


def fatcarbon(s):
    """FATCarbon's container, of sources/mac/fatcarbon/fatcarbon.c and Metrowerks' own source of the pointer glue"""
    work = s.out / "link" / "fatcarbon"
    shutil.rmtree(work, ignore_errors=True)
    work.mkdir(parents=True)
    glue = s.pro63 / "MacOS Support" / "Libraries" / "Runtime" / "Runtime PPC" / "(Sources)" / "runtime.c"
    inputs = []
    for f in (SOURCES / "mac" / "fatcarbon" / "fatcarbon.c", glue):
        o = work / (f.stem + ".o")
        rc, msg = mwcppc(s.b0160, FAT_LINE.split() + ["-i", s.ui, "-o", o, f], work)
        if rc or not o.exists():
            raise BuildError("compile failed: %s\n%s" % (f.name, msg[-3000:]))
        o.write_bytes(source_path(o.read_bytes(), winpath(f)))
        inputs.append(winpath(o))
    for name, syms in FAT_IMPORTS:
        gen_stub(work / name, [(n, TVECTOR) for n in syms])
        inputs += ["-wi", winpath(work / name)]
    out = work / "out.ppc"
    rc, log = run_exe(s.mwlinkppc, ["-nodefaults", "-msgstyle", "gcc", "-xm", "a", "-macbinary", "off", "-b", "-o", "out.ppc", "-map", "out.map", "-m", "main",
                                    "-init", "Initialize", "-term", "Terminate", "-fragname", LAYOUT[3][1]] + inputs, cwd=work, env=s.link_env, timeout=600)
    if rc or not out.exists():
        raise BuildError("the FATCarbon link wrote nothing\n%s" % log[-2000:])
    raw = out.read_bytes()
    for n in RENAMED:
        if raw.count(n) != 1:
            raise BuildError("FATCarbon's loader does not name %s once" % n.decode())
        raw = raw.replace(n, b"GetSharedLibrary")
    return raw[:container_len(raw)]


# -- the data fork ---------------------------------------------------------------------------------
LAYOUT = [("classic", "EV Nova.ppc"), ("carbon", "EV Nova.carbon"), ("rezlib", "RezLib"), ("fatcarbon", "FATCarbon 1.5.1")]


def container_len(raw):
    """A PEF container's own length: the end of its furthest section."""
    n = struct.unpack_from(">H", raw, 32)[0]
    return max(sum(struct.unpack_from(">II", raw, 40 + 28 * i + 16)) for i in range(n))


# RezLib 1.1.5a0 by Ian Ollmann, built 2001-08-31, the same in all nine versions
REZ_LINE = "-dialect c++ -opt level=4,schedule,peephole -enum min -nomapcr -Cpp_exceptions on -RTTI off -tb on"
REZ_UNITS = ("RLDisplay", "RLClassicDisplay", "RLCocoaDisplay", "RLSwitchResDisplay")       # the order of the link
REZ_STAMP = 0xB7B570CE


def rezlib(s, pin_date):
    """RezLib's container, of sources/mac/rezlib and the libraries of CodeWarrior Pro 6.3"""
    work, src, msl, support = s.out / "link" / "rezlib", SOURCES / "mac" / "rezlib", s.pro63 / "MSL", s.pro63 / "MacOS Support"
    shutil.rmtree(work, ignore_errors=True)
    work.mkdir(parents=True)
    text = work / "prefix.h"
    text.write_text("#define TARGET_API_MAC_CARBON 1\n#include <MacHeaders.c>\n")
    args = REZ_LINE.split() + ["-prefix", text, "-i", src, "-i", SOURCES / "include"]
    for d in (s.pro7 / "MacOS Support" / "Universal" / "Interfaces" / "CIncludes", support / "MacHeaders", msl / "MSL_C" / "MSL_Common" / "Include",
              msl / "MSL_C" / "MSL_MacOS" / "Include", msl / "MSL_C++" / "MSL_Common" / "Include"):
        args += ["-isys", d]
    inputs = []
    for u in REZ_UNITS:
        f, o = src / (u + ".cpp"), work / (u + ".o")
        rc, msg = mwcppc(s.b0167, args + ["-o", o, f], work)
        if rc or not o.exists():
            raise BuildError("compile failed: %s\n%s" % (f.name, msg[-3000:]))
        o.write_bytes(source_path(o.read_bytes(), winpath(f)))
        inputs.append(o)
    inputs += [msl / "MSL_C++" / "MSL_MacOS" / "Lib" / "PPC" / "MSL C++.PPC.Lib", msl / "MSL_C" / "MSL_MacOS" / "Lib" / "PPC" / "MSL C.Carbon.Lib",
               support / "Libraries" / "Runtime" / "Runtime PPC" / "Libs" / "MSL RuntimePPC.Lib",
               s.carbonlib131_sdk / "MacOS Support" / "Universal" / "Libraries" / "StubLibraries" / "CarbonLib"]
    rc, log = run_exe(s.mwlinkppc, ["-nodefaults", "-msgstyle", "gcc", "-xm", "s", "-macbinary", "off", "-o", "RezLib", "-map", "RezLib.map",
                                    "-init", "__myinitialize", "-term", "__myterminate", "-f", winpath(src / "RezLib.exp"), "-fragname", "RezLib"] +
                      [winpath(p) for p in inputs], cwd=work, env=s.link_env, timeout=600)
    out = work / "RezLib"
    if rc or not out.exists():
        raise BuildError("the RezLib link wrote nothing\n%s" % log[-2000:])
    raw = out.read_bytes()
    if pin_date:
        raw = raw[:16] + struct.pack(">I", REZ_STAMP) + raw[20:]
        out.write_bytes(raw)
    return raw


def build(target, out, pin_date=True):
    s = Setup(out, target)
    say("  [1/3] compile")
    compile_all(s)
    parts = {"RezLib": rezlib(s, pin_date)}         # first: the Carbon fragment links against it
    for frag in FRAGS:
        say("  [2/3] link %s" % frag)
        raw = link(s, frag)
        if pin_date:
            raw = raw[:16] + struct.pack(">I", s.v["stamps"][FRAGS.index(frag)]) + raw[20:]
        parts[FRAGNAME[frag]] = raw[:container_len(raw)]
    say("  [3/3] data fork")
    raw = fatcarbon(s)
    parts["FATCarbon 1.5.1"] = raw[:16] + struct.pack(">I", s.v["stamps"][2]) + raw[20:] if pin_date else raw
    fork = b""
    for _k, name in LAYOUT:
        n = -len(fork) % 16
        fork += (s.v.get("leftover", bytes(n)) if name.startswith("FATCarbon") else bytes(n)) + parts[name]
    dst = out / "EV Nova"
    dst.write_bytes(fork)
    return dst
