"""The resource fork of EV Nova for classic Mac OS, 1.0.0 to 1.0.10: the 68k program (CODE 0 to 11, DATA) built from the same
sources as the two PowerPC ones, and the fork round it (rfork.py). macppc.py has built the data fork before.

  compile  the game: MW C/C++ 68K 2.4.1 b0160, the Mac plugin, under m68kemu.py; its libraries: MWC68K.exe 2.4 b0131, each on its own line
  link     MacOS 68K Linker 2.4 b0131, the Mac plugin, under mwlinkemu.py; order and segments: sources/mac/link/objects-68k[-VERSION].txt
  LDEF     the list definition, a code resource of its own: sources/mac/code68k/evldef.c, the game's compiler and linker
  fork     the program, 23 or 24 small resources from rfork.py, art and texts from the user's copy (rfork.COPIED)
"""
import concurrent.futures
import re
import shutil
import sys
import tempfile
from pathlib import Path

from . import macppc, rfile, rfork
from .host import JOBS, PATHS, BuildError, run, run_exe, say, winpath

GAME = ("-dialect c -opt level=0 -enum min -nomapcr -Cpp_exceptions off -model smart -mc68020 -intsize 2 -double 10 "
        "-align power -far data -inline auto -sym on")
BASE = "-mbg off -Cpp_exceptions off -enum min -intsize 4 -nomapcr "
SMART = "-opt level=4 -inline smart -align mac68k -mc68020 -model smart"
IMAGES = "-opt level=4 -inline smart -align power -mc68020 -model farcode"
PUBLIC = "-sym on -opt level=4 -inline auto,deferred -align mac68k -mc68020 -model far"
LIBS = [        # (its files, its line, its model since 1.0.9 where that changed)
    (r"^dt_\w+\.c$", IMAGES, "far"),                                                       # Draw Tool
    (r"^(j(?!pegcrt)|png12[158]_)", PUBLIC, None),                                          # libjpeg, libpng
    (r"^z1(14|2[13])_", PUBLIC.replace(" -mc68020", ""), None),                             # zlib
    (r"^(file_tool|ft_\w+)\.c$", SMART, "smart,fardata,farstrings"),                       # File Tool
    (r"^(MoreFiles|MoreFilesExtras|Search)\.c$", SMART.replace("level=4", "level=2"), None),
    (r"^(it_\w+|parse_tool|input_tool)\.c$", SMART.replace("mac68k", "power") + ",fardata", None),      # Interface Tool
    (r"^atvideo\w+\.c$", SMART, None),
    (r"^(atsound|atsnddrvmac|atadpcm|atieee)\.c$", SMART.replace("-model", "-noa6 -model"), None),       # SoundTool
    (r"^(reg_tool_3|rt3_common|rt3nag)\.c$", "-opt level=4 -inline auto,deferred -align power -mc68020 -noa6 -model smart", "smart,fardata"),
    (r"", SMART, "far"),                                                                    # the rest of AmbrosiaTools
]
# 1.0.0 links RT3's debug library: each function ends with its name for MacsBug, the checks report
RT3_DEBUG = "-opt level=0 -inline off -mbg full -DAT_DEBUG -align power -mc68020 -model smart"
# the released libraries of the link: the folder's key in Setup, the file
RUNTIME, MSL68K = "MacOS Support/Libraries/", "MSL/MSL_C/MSL_MacOS/Lib/68K/"
RELEASED = {
    "MacOS": ("pro63", RUNTIME + "MacOS 68K/MacOS.lib"),
    "MSL_C": ("pro63", MSL68K + "MSL C.68K (2i).Lib"),
    "ICGlue": ("pro7", "MacOS Support/Universal/Libraries/Classic68kLibraries/ICGlueFar.o"),
    "Runtime": ("pro63", RUNTIME + "Runtime/Runtime 68K/Libs/MSL Runtime68K.Lib"),
    "SIOUX": ("pro63", MSL68K + "MSL SIOUX.68K.Lib"),
    "MathLib": ("pro63", RUNTIME + "MacOS 68K/MathLib68K/MathLib68K (Model Near)/MathLib68K (2i).Lib"),
}
# The list definition: its source, id and name. A project of its own: code for the 68000, a name for MacsBug behind the function
LDEF, LDEF_ID, LDEF_NAME = "mac/code68k/evldef.c", 128, b"EV LDEF"
# The socket listener, and the array that carries its words for all programs
LISTENER, LISTENER_WORDS = "mac/code68k/ddplistener.c", ("mac/at/atnetatalk.c", "sListenerCode")
# MWC68K.exe reads a byte that it never set, the low one of an address: where it is 0, a call with one argument gets a needless `movea.l'.
# So one object in about thirty is too long, by where its memory lay. The shortest of TRIES counts, each with an environment of another length
TRIES = 4
# Apple's headers came precompiled, by a project without far data: `qd' lies near A5 in every unit, the C library's tables do not
PREFIX = ("#define NOVA_VER %d\n" + "".join("#include <%s.h>\n" % h for h in ("ConditionalMacros", "MacTypes", "stddef", "stdlib", "string", "stdio", "ctype", "math"))
          + "#pragma far_data off\n#include <" + macppc.PREFIX["classic"] + ">\n#pragma far_data reset\n")


class Setup:
    """macppc's Setup S and what the 68k program needs besides"""

    def __init__(self, s):
        self.s, self.out = s, s.out / "68k"
        self.compiler, self.linker = (PATHS[k] for k in ("plugin68k", "linker68k"))
        self.mwc68k, self.mwlink68k = (PATHS["pro6_tools"] / f for f in ("MWC68K.exe", "MWLink68K.exe"))
        self.pro63, self.pro7 = s.pro63, s.pro7
        self.prefix = self.out / "prefix-src.h"
        self.dirs = [macppc.SOURCES / "mac" / "pef", s.ui, macppc.SOURCES / "mac" / "include"] + s.msl      # where a prefix finds its headers

    def flags(self, dirs, path=str):
        return [x for d in dirs for x in ("-i", path(d))]


def emulated(script, plugin, args, cwd):
    return run([sys.executable, Path(__file__).resolve().parent / script, "--plugin", plugin] + list(args), cwd=cwd, timeout=1800)


def library_line(s, f):
    """The flag line of library file F, None for a unit of the game"""
    if f.parent.name not in macppc.LIB_DIRS:
        return None
    line, later = next((line, later) for rx, line, later in LIBS if re.search(rx, f.name))
    if s.v["num"] == 10000 and f.stem in ("reg_tool_3", "rt3_common", "rt3nag"):
        line = RT3_DEBUG
    if later and s.v["num"] > 10008:
        line = re.sub(r"(?<=-model )\S+", later, line)
    return BASE + line


def compile_game(k, f, obj):
    args = ["-w", "off"] + GAME.split() + k.flags(macppc.includes_for(k.s, f) + [f.parent])
    args += ["-prefix", k.prefix] + [x for d in k.dirs for x in ("-isys", d)]
    with tempfile.TemporaryDirectory() as tmp:
        rc, msg = emulated("m68kemu.py", k.compiler, args + ["-o", obj, f], tmp)
    if rc or not obj.exists():
        raise BuildError("%s does not compile\n%s" % (f.name, msg[-3000:]))


def own_headers(f):
    """MoreFiles includes all it needs itself: no prefix, and Universal Interfaces 3.4"""
    return f.parent.name == "morefiles"


def compile_library(k, f, obj):
    s = k.s
    dirs = macppc.includes_for(s, f) + [f.parent]
    if own_headers(f):
        ui = k.pro7 / "MacOS Support" / "Universal" / "Interfaces" / "CIncludes"
        dirs = [ui if d == s.ui else d for d in dirs]
    if own_headers(f) or f.parent.name in macppc.BARE:
        prefix, system = ["-DNOVA_VER=%d" % s.v["num"]], dirs
    else:
        prefix, system = ["-prefix", winpath(k.prefix)], k.dirs + dirs
    args = library_line(s, f).split() + prefix + k.flags(dirs, winpath) + ["-i-"] + k.flags(system, winpath)
    args = ["-nolink", "-nodefaults", "-w", "off", "-maxerrors", "20"] + args + ["-o", winpath(obj), winpath(f)]
    made = []
    for n in range(TRIES):
        obj.unlink(missing_ok=True)
        rc, msg = run_exe(k.mwc68k, args, cwd=k.out, env=dict(k.s.link_env, LAYOUT="x" * 300 * n))
        if rc or not obj.exists():
            raise BuildError("%s does not compile\n%s" % (f.name, msg[-3000:]))
        made.append(obj.read_bytes())
    obj.write_bytes(min(made, key=len))


def compile_all(k):
    """[(kind, value)] of the link list, `obj` with its object"""
    s, objdir = k.s, k.out / "obj"
    objdir.mkdir()
    k.prefix.write_text(PREFIX % s.v["num"])
    order = macppc.link_list(s, "68k")
    todo = [f for kind, f in order if kind == "obj"]
    libs = {f for f in todo if library_line(s, f)}
    say("  compiling %d units, %d of them the libraries' (%d at a time) ..." % (len(todo), len(libs), JOBS))
    with concurrent.futures.ThreadPoolExecutor(JOBS) as ex:
        work = [ex.submit(compile_library, k, f, objdir / (f.stem + ".o")) if f in libs else
                ex.submit(compile_game, k, f, objdir / (f.stem + ".o")) for f in todo]
        for w in concurrent.futures.as_completed(work):
            w.result()
    return [(kind, objdir / (x.stem + ".o") if kind == "obj" else x) for kind, x in order]


def released(k, name):
    """A released library's file. The linker plugin reads no MPW object: the linker for Windows makes a library of it"""
    root, file_ = RELEASED[name]
    path = getattr(k, root).joinpath(*file_.split("/"))
    if path.suffix != ".o":
        return path
    lib = k.out / (name + ".lib")
    rc, msg = run_exe(k.mwlink68k, ["-library", "-o", winpath(lib), winpath(path)], cwd=k.out, env=k.s.link_env)
    if rc or not lib.exists():
        raise BuildError("no library of %s\n%s" % (path.name, msg[-1000:]))
    return lib


def link(k, order):
    """The program's own resource fork, a Fork"""
    app, args = k.out / "app.rsrc", []
    for kind, x in order:
        args += ["-sb", x] if kind == "seg" else [released(k, x) if kind == "lib" else x]
    rc, msg = emulated("mwlinkemu.py", k.linker, ["-map", k.out / "link.map", "-o", app] + args, k.out)
    (k.out / "link.log").write_text(msg)
    undef = sorted(set(re.findall(r"'([^']+)' referenced from", re.sub(r"\s*\n>\s*", " ", msg.replace("\r", "")))))
    if undef:
        raise BuildError("the 68k program does not link: %d undefined names, first %s" % (len(undef), " ".join(undef[:8])))
    if rc or not app.exists():
        raise BuildError("the 68k program does not link\n%s" % msg[-2000:])
    return rfile.Fork.parse(app.read_bytes())


def compile_alone(k, rel, more=()):
    """The object of a file that is no part of the program, for the 68000"""
    f = macppc.SOURCES.joinpath(*rel.split("/"))
    obj = k.out / (f.stem + ".o")
    rc, msg = emulated("m68kemu.py", k.compiler, GAME.replace("-mc68020 ", "").split() + list(more) + ["-i", k.s.ui, "-o", obj, f], k.out)
    if rc or not obj.exists():
        raise BuildError("%s does not compile\n%s" % (f.name, msg[-3000:]))
    return obj


def check_listener(k):
    """The words of the array are what the assembler makes of the listener's text, or an error"""
    path, name = LISTENER_WORDS
    text = macppc.SOURCES.joinpath(*path.split("/")).read_text(encoding="latin-1")
    words = re.findall(r"0x([0-9a-f]{4})\b", re.search(name + r"\[\] = \{([^}]*)\}", text)[1])
    if not words or bytes.fromhex("".join(words)) not in compile_alone(k, LISTENER).read_bytes():
        raise BuildError("%s of %s is not what %s assembles to" % (name, path, LISTENER))


def list_definition(k):
    """LDEF 128, a Res"""
    obj, out = compile_alone(k, LDEF, ["-macsbug", "old", "-xm", "c"]), k.out / "ldef.rsrc"
    # the panel `68K Project`: type code resource; the resource's name, type and id
    panel = [(2, b"\0\2"), (0x53, bytes([len(LDEF_NAME)]) + LDEF_NAME), (0x94, b"LDEF"), (0x98, LDEF_ID.to_bytes(2, "big"))]
    rc, msg = emulated("mwlinkemu.py", k.linker, [x for at, b in panel for x in ("-pref", "68K Project:%d=%s" % (at, b.hex()))] + ["-o", out, obj], k.out)
    if rc or not out.exists():
        raise BuildError("the list definition does not link\n%s" % msg[-2000:])
    return rfile.Fork.parse(out.read_bytes()).get(b"LDEF", LDEF_ID)


def build(target, out, data_fork):
    """(the resource fork's file, [what differs from the user's copy]); DATA_FORK: the file that cfrg 0 describes"""
    s = macppc.Setup(out, target)
    k = Setup(s)
    shutil.rmtree(k.out, ignore_errors=True)
    k.out.mkdir(parents=True)
    say("  [1/3] 68k: compile")
    order = compile_all(k)
    check_listener(k)
    say("  [2/3] 68k: link")
    program = link(k, order)
    program.add(list_definition(k))
    say("  [3/3] resource fork")
    user_bytes = rfile.resource_fork(s.rsrc.read_bytes())
    user = rfile.Fork.parse(user_bytes)
    fork, count = rfork.build(s.v["ver"], program, data_fork.read_bytes(), user)
    say("  " + rfork.copied_line(count["copy"]))
    built = fork.write()
    dst = s.out / "EV Nova.rsrc"
    dst.write_bytes(built)
    return dst, rfork.differences(fork, user) if built != user_bytes else []
