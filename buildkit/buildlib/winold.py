"""The sources of win 1.0.6 and 1.0.6.1 as their own project had them: C, on mwcc 3.0.3 build 343, the game in the exe's own
translation units. A copy of sources/ in a work folder, as tools/winver.py stages it (Research/win-1.0.6-pin.md):

  units    each umbrella of sources/mac/tu and sources/win106/tu that includes a file of engine/, port/ or lib/ becomes one
           text, its live lines alone, every function where the exe has it: the umbrella's `// WIN106 ORDER:` lines say which
           move (truth, live, body, declared, tables, move, reorder, assemble)
  runtime  the other files one by one; zlib 1.1.4 and libpng 1.2.1 from sources/mac and sources/win106
  headers  the islands of C++ linkage go: these versions are C
"""
import re
from pathlib import Path

from .host import REPO, BuildError

SOURCES = REPO / "sources"
# the game's line, each part an exe fact; _MSL_USE_INLINE=0 stands in for the project's own prefix file
GAME = "-opt level=4,intrinsics -inline auto -enum min -Cpp_exceptions off -proc pentiumpro -d _MSL_USE_INLINE=0 -str pool"
EXCLUDE = ("include", "cefix", "mac", "rsrc")
# the 335 compiler's sound files are on 343 here; the public libraries: folder -> (its prefix, the prefix of the 1.0.10 files
# in runtime/ it stands in for, a runtime file that has the library's line); the callers that see their headers
SOUND = ("atadpcm", "atieee", "atsnddrv", "atsound")
PUBLIC = {"zlib114": ("z114_", "z", "zutil.c"), "libpng121": ("png121_", "", "png.c")}
HEADERS = {"dt_png.c": ("libpng121", "zlib114"), "memory.c": ("zlib114",), "atzstream.c": ("zlib114",)}
UNSTABLE = {"png121_pngrtran"}        # build 343 now and then writes other code for this text: three objects must agree

def sources():
    """The files compiled one by one, umbrellas aside."""
    pub = {d: sorted((SOURCES / "mac" / d).glob("*.c")) + sorted((SOURCES / "win106" / d).glob("*.c")) for d in PUBLIC}
    gone = {x + p.name[len(PUBLIC[d][0]):] for d, v in pub.items() for p in v for x in ("", PUBLIC[d][1])}
    own = [p for p in sorted(SOURCES.rglob("*.c")) if p.relative_to(SOURCES).parts[0] not in EXCLUDE and p.parent.name not in ("tu",) + tuple(PUBLIC)]
    return [p for p in own if p.parent.name != "runtime" or p.name not in gone] + [p for v in pub.values() for p in v]


def public(rel):
    """the public library's folder that holds REL (mac/ or win106/), None for a file of our own"""
    return rel.parts[1] if rel.parts[0] in ("mac", "win106") and rel.parts[1] in PUBLIC else None


def with_old_text(p, text):
    """TEXT with each .inc that carries WIN106 markers in the place of its #include"""
    def put(m):
        inc = p.parent / m[1]
        t = inc.read_bytes().decode("utf-8") if inc.is_file() else ""
        return f'#line 1 "{m[1]}"\n{t}#line {text.count(chr(10), 0, m.end()) + 2} "{p.name}"' if re.search(r"(?m)^// WIN106:", t) else m[0]
    return re.sub(r'(?m)^#include "(\w+\.inc)"(?=\r?$)', put, text)


def line_for(rel, text, rev):
    """(the name of its // COMPILER: line or None for build 343, flags) of a source"""
    head = "\n".join(text.splitlines()[:30])
    m = re.search(r"^\s*//\s*COMPILE:\s*(.+?)\s*$", head, re.M)
    c = re.search(r"^\s*//\s*COMPILER:\s*(.+?)\s*$", head, re.M)
    if not m:
        raise BuildError("%s has no // COMPILE: line" % rel)
    own, d = m.group(1), " -DNOVA_REV=%d" % rev
    dirs = tuple(PUBLIC)[::-1] if public(rel) else HEADERS.get(rel.name, ())
    dirs = [x for x in dirs if not public(rel) or x in (public(rel), "zlib114")]
    d += "".join(" -i " + x for x in dirs)                           # the public headers first: win.py names the folders
    if c and rel.stem not in SOUND:
        return c.group(1), own + d                                  # AmbrosiaTools, zlib, libpng, libjpeg: 335, as in 1.0.10
    if rel.name == "imagecicn.c":                                   # inside BurgerLib in these exes
        own = (SOURCES / "runtime" / "burgerppat.c").read_text(encoding="latin-1").splitlines()[0].split("COMPILE:")[1].strip()
    elif rel.parts[0] in ("engine", "port", "lib"):
        return None, GAME + d
    if rel.stem not in SOUND:                                       # BurgerLib and Vorbis: C, and -align 1
        own = own.replace(" -lang c++ -bool off", "").replace("-align 4", "-align 1")
    return None, own.replace(",noieeefp", "") + d                   # the rest of 1.0.10's line; 343 has no noieeefp


# -- the exe's translation units (tools/winver.py, the same functions) --------------------------------
TU_DIRS = "mac/tu", "win106/tu"     # the umbrellas: one set for both platforms, and the objects of the port


def known(rev):
    """the macros a win 1.0.6.x compile settles: {name: value or None = undefined}"""
    k = dict.fromkeys(("TARGET_OS_MAC", "CEFIX", "TARGET_API_MAC_CARBON", "TARGET_API_MAC_OS8",
                       "MAC_RT_PICK", "MAC_GAMEUTILS_ONLY", "MAC_PARTICLES_ONLY", "MAC_NO_FASTRANDOM", "MAC_FASTRANDOM_ONLY"))
    return dict(k, NOVA_VER=10006, NOVA_REV=rev)


def truth(kind, expr, k):
    """an #if line's value under K, None when it names anything else"""
    expr = re.sub(r"/\*.*?\*/|//.*", " ", expr).strip()
    if kind != "if":
        return None if expr not in k else (k[expr] is not None) == (kind == "ifdef")
    e = re.sub(r"\bdefined\s*(?:\(\s*(\w+)\s*\)|(\w+))", lambda m: str(int(k[m[1] or m[2]] is not None)) if (m[1] or m[2]) in k else "?", expr)
    e = re.sub(r"\b[A-Za-z_]\w*\b", lambda m: str(k[m[0]] or 0) if m[0] in k else "?", e)
    if "?" in e or "\\" in e:
        return None
    return bool(eval(re.sub(r"!(?!=)", " not ", e.replace("&&", " and ").replace("||", " or ")), {"__builtins__": {}}))


def live(lines, k):
    """LINES with the arms K rules out, and the directives that choose them, emptied: the count of lines stays"""
    res, st = [], []            # per open #if: [an arm was taken, this arm is live, settled]
    for l in lines:
        m = re.match(r"\s*#\s*(ifdef|ifndef|if|elif|else|endif)\b(.*)", l)
        up = all(x[1] for x in (st if not m or m[1].startswith("if") else st[:-1]))
        if not m:
            res.append(l if up else "")
            continue
        if m[1].startswith("if"):
            t = truth(m[1], m[2], k) if up else False
            st.append([bool(t), t is not False, t is not None])
            res.append("" if st[-1][2] else l)
            continue
        x = st[-1]
        if m[1] == "endif":
            st.pop()
        elif x[2]:
            t = m[1] == "else" or (truth("if", m[2], k) if up else False)
            if t is None and not x[0]:
                raise BuildError("an #elif it cannot settle: " + l)
            x[1] = bool(t) and not x[0]
            x[0] |= bool(t)
        res.append("" if x[2] else l)
    return res


def unit_files(rev):
    """{TU name: (umbrella path, its lines, live ones only)} of the umbrellas that hold a file of ours"""
    res = {}
    for p in sorted(x for d in TU_DIRS for x in (SOURCES / d).glob("*.c")):
        ls = live(p.read_text(encoding="utf-8").replace("\r\n", "\n").split("\n"), known(rev))
        if any(re.match(OURS, l) for l in ls):
            res[re.sub("TU$", "", p.stem)] = p, ls
    return res


OURS = r'\s*#include\s+"\.\./\.\./((?:engine|port|lib)/\w+\.c)"'
MOVE = r"\s*//\s*WIN106 ORDER:\s*(\w+(?:\.\.\w+|(?:\s*,\s*\w+)*))\s+(?:of\s+(\w+)\.c\s+)?(?:before\s+(\w+)|last\b)"        # names, their file if not this unit's, the next function; `last`: the unit's end


def moves(ls):
    return [(re.split(r"\s*,\s*", m[1]), m[2], m[3]) for m in filter(None, (re.match(MOVE, l) for l in ls))]


def body(ls, name):
    """(first, end) of the lines of the function NAME: its comment block, its markers, its text to the closing brace; None"""
    for i, l in enumerate(ls):
        if not re.match(r"[A-Za-z_].*\b%s\)?\s*\(" % re.escape(name), l):
            continue
        j = i
        while j < len(ls) and not re.search(r"[;{]\s*(//.*|/\*.*)?$|^#include .*\.inc\"", ls[j]):
            j += 1
        if j == len(ls) or re.search(r";\s*(//.*|/\*.*)?$", ls[j]):
            continue                                        # a prototype
        e = next(x for x in range(j, len(ls)) if ls[x].startswith(("}", "#include"))) + 1       # the body may be an .inc
        while i:                                            # a live() line that was a directive is empty here
            x = i - 1
            while x and not ls[x].strip():
                x -= 1
            if re.match(r"\s*//", ls[x]) and (x == i - 1 or re.match(r"\s*//\s*(FUNCTION|ABSENT|WIN106|MAC)", ls[x])):
                i = x
            elif x == i - 1 and ls[x].rstrip().endswith("*/"):
                while "/*" not in ls[x]:
                    x -= 1
                if not ls[x].lstrip().startswith("/*"):
                    break                                   # a comment behind a declaration
                i = x
            else:
                break
        return i, e
    return None


def declared(ls):
    """[(first, end, names it declares, identifiers it uses)] of the #defines and file-scope declarations of LS, functions left out"""
    res, i = [], 0
    ids = lambda t: set(re.findall(r"[A-Za-z_]\w*", re.sub(r'/\*.*?\*/|//[^\n]*|"(?:\\.|[^"\\\n])*"', " ", t, flags=re.S)))
    while i < len(ls):
        l, e = ls[i], i + 1
        if m := re.match(r"\s*#\s*define\s+(\w+)", l):
            while ls[e - 1].endswith("\\"):
                e += 1
            res.append((i, e, {m[1]}, ids("\n".join(ls[i:e]))))
        elif re.match(r"[A-Za-z_]", l) and not re.match(r"EXTERN_C(PP)?_(BEGIN|END)", l):
            bare = lambda x: re.sub(r"/\*.*?(\*/|$)|//.*", "", x).rstrip()
            t = bare(l)
            while e < len(ls) and not (ls[e - 1].startswith("}") if re.search(r"\{$", t, re.M) else re.search(r"[;}]$", t)):
                t += "\n" + bare(ls[e])
                e += 1
            if t.rstrip().endswith(";"):
                flat = re.sub(r"\{[^{}]*\}", "{}", t)
                names = set(re.findall(r"(\w+)\s*(?=[;,=\[(]|\{\})", flat))
                for x in re.findall(r"\benum\b[^{]*\{([^}]*)\}", t):
                    names |= ids(x)
                res.append((i, e, names, ids(t)))
        i = e
    return res


def tables(ls, name):
    """(first, end) of the lines of the initialised globals A to B of NAME `A..B`, with a comment line right above A; None"""
    a, _, b = name.partition("..")
    at = {n: (i, e) for i, e, names, _ in declared(ls) for n in names & {a, b} if re.search(r"\b%s\b[^;=]*=" % n, ls[i])}
    if len(at) < 2:
        return None
    i = at[a][0]
    return i - (i > 0 and bool(re.match(r"/\*.*\*/\s*$", ls[i - 1]))), at[b][1]


def move(tu, ch, name, u, before):
    """Take the function NAME, or the tables A..B, out of its place in TU U and put it before BEFORE in TU, with the declarations it needs that
    stand between the two (from another TU: copies of them, `extern' for a global's definition, but a static that only NAME used is moved).
    BEFORE None: the end."""
    text = lambda u: [x[2] for x in ch[u]]
    at, to = (tables if ".." in name else body)(text(u), name), body(text(tu), before) if before else (len(ch[tu]),) * 2
    if not at or not to:
        raise BuildError(f"{tu}: ORDER names {before if at else name}, which has no body here")
    a, e = at
    if u == tu and a < to[0]:
        cut, ch[tu][a:e] = ch[tu][a:e], []
        ch[tu][to[0] - (e - a):to[0] - (e - a)] = cut
        return
    lo = to[0] if u == tu else 0
    here, need, take = ch[u][lo:a], set(re.findall(r"[A-Za-z_]\w*", "\n".join(text(u)[a:e]))), []
    for i, j, names, uses in reversed(declared([x[2] for x in here])):
        if names & need:
            take.append((i, j))
            need |= uses
    take.reverse()
    cut = []
    for i, j in take:
        (f, n, l), rest = here[i], here[i + 1:j]
        t = " ".join([l] + [x[2] for x in rest])
        if u != tu and not re.match(r"#|(extern|typedef|static|NOVA_STATIC|enum)\b", l) and not re.search(r"[=({]", re.sub(r"/\*.*?\*/|//.*", "", t)):
            l = "extern " + l
        cut += [(f, n, l)] + rest
    cut += ch[u][a:e]
    del ch[u][a:e]
    if u == tu:
        for i, j in reversed(take):
            del ch[u][lo + i:lo + j]
    ch[tu][to[0]:to[0]] = cut
    if u != tu:
        words = re.findall(r"[A-Za-z_]\w*", re.sub(r'/\*.*?\*/|//[^\n]*', " ", "\n".join(text(u)), flags=re.S))
        for i, j in reversed(take):
            i, j = i + lo, j + lo
            t = " ".join(text(u)[i:j])
            names = next(d[2] for d in declared(text(u)) if d[0] == i)
            if re.match(r"(NOVA_)?STATIC\b", t, re.I) and not re.search(r"[=(]", t) and all(words.count(n) == 1 for n in names):
                del ch[u][i:j]


def reorder(text):
    """TEXT, a runtime file compiled alone, with the moves its own ORDER lines name"""
    ch = {0: [(None, 0, l) for l in text.replace("\r\n", "\n").split("\n")]}
    for names, _, before in moves([x[2] for x in ch[0]]):
        for n in names:
            move(0, ch, n, 0, before)
    return "\n".join(x[2] for x in ch[0])


def assemble(rev):
    """{unit name: text}: each umbrella of the version as one text, functions where the exe has them"""
    units, ch = unit_files(rev), {}             # ch: per unit its lines, each with its file and line number
    for tu, (p, ls) in units.items():
        ch[tu], k = [], known(rev)
        for l in ls:
            x, m = re.match(r"\s*#\s*(define|undef)\s+(\w+)\s*(\d*)", l), re.match(OURS, l)
            if x:
                if x[2] in k:                               # a macro that picks a part of the next file
                    k[x[2]] = int(x[3] or 1) if x[1] == "define" else None
                ch[tu].append((None, 0, l))
            elif m:
                t = (SOURCES / m[1]).read_bytes().decode("utf-8").replace("\r\n", "\n")
                ch[tu] += [(m[1], n, x) for n, x in enumerate(live(t.split("\n"), k), 1)]
    for tu, (_, ls) in units.items():
        for names, f, before in moves(ls):
            u = next(u for u in ch if any(Path(x[0] or "").stem == f for x in ch[u])) if f else tu
            for n in names:
                move(tu, ch, n, u, before)
    res = {}
    for tu in units:
        text, last = [""], None
        for f, n, l in ch[tu]:
            if f and last != (f, n - 1):
                text.append('#line %d "%s"' % (n, f))
            last = f, n
            text.append(l)
        res[tu] = "\n".join(text) + "\n"
    return res


def stage(root, rev):
    """Write ROOT/sources; return [(source below it, compiler name or None, [flags])] of everything to compile."""
    src = root / "sources"

    def write(rel, data):
        p = src / rel
        p.parent.mkdir(parents=True, exist_ok=True)
        p.write_bytes(data)
    for p in sorted((SOURCES / "include").rglob("*")):
        if p.is_file():
            b = re.sub(rb"#pragma cplusplus (on|reset)", b"/* cplusplus */", p.read_bytes())
            b = re.sub(rb"#if defined\(__MWERKS__\) && !TARGET_OS_MAC(\r?\n#define EXTERN_CPP_BEGIN)", rb"#if 0\1", b)
            write(p.relative_to(SOURCES), b)
    for p in [p for d in tuple(PUBLIC) + ("include",) for p in (SOURCES / "mac" / d).glob("*.h")] + \
            [p for p in SOURCES.rglob("*.inc") if p.relative_to(SOURCES).parts[0] not in EXCLUDE] + \
            [SOURCES / "mac" / "spriteworld" / "blitpixieutils.c"]:             # lib/blitpixiememcopy.c reads it
        write(p.relative_to(SOURCES), p.read_bytes())
    todo = []

    def add(rel, text, compiler, flags):
        write(rel, text.encode("utf-8"))
        flags = flags.split()
        for i, f in enumerate(flags):
            if f in PUBLIC and flags[i - 1] == "-i":
                flags[i] = str(src / "mac" / f)
        todo.append((rel, compiler, flags))
    inside = set()
    for _p, ls in unit_files(rev).values():
        inside |= {Path(m[1]).stem for m in (re.match(OURS, l) for l in ls) if m}
    for tu, text in assemble(rev).items():
        add(Path("tu") / (tu + ".c"), text, None, GAME + " -DNOVA_REV=%d" % rev)
    for p in sources():
        rel = p.relative_to(SOURCES)
        if p.stem in inside:
            continue
        text = with_old_text(p, p.read_bytes().decode("utf-8"))
        lines = text
        if public(rel):                                 # the library's text has no line of its own
            lines = (SOURCES / "runtime" / PUBLIC[public(rel)][2]).read_text(encoding="utf-8")
        add(rel, reorder(text) if "WIN106 ORDER" in text else text, *line_for(rel, lines, rev))
    return todo
