"""COFF objects and archives: reading symbol tables, renaming symbols."""
import struct
from pathlib import Path

EXTERNAL = 2


def symbols(b):
    """[(record index, name, section number, storage class, value)] of a COFF object."""
    if len(b) < 20:
        return []
    nsec, _ts, symp, nsym, _opt = struct.unpack_from("<HIIIH", b, 2)
    strtab = symp + nsym * 18
    out, i = [], 0
    while i < nsym:
        e = b[symp + i * 18:symp + i * 18 + 18]
        if e[:4] == b"\0\0\0\0":
            off = struct.unpack_from("<I", e, 4)[0]
            name = b[strtab + off:b.index(b"\0", strtab + off)].decode("latin-1")
        else:
            name = e[:8].rstrip(b"\0").decode("latin-1")
        value, sec, _t, sc, naux = struct.unpack_from("<IhHBB", e, 8)
        out.append((i, name, sec, sc, value))
        i += 1 + naux
    return out


def defined(b):
    """External names an object defines (a COMMON counts)."""
    return {n for _i, n, sec, sc, v in symbols(b) if sc == EXTERNAL and (sec > 0 or (sec == 0 and v > 0))}


def undefined(b):
    return {n for _i, n, sec, sc, v in symbols(b) if sc == EXTERNAL and sec == 0 and v == 0}


def rename(b, renames):
    """B with every external symbol record named in RENAMES renamed; the string table grows."""
    _nsec, _ts, symp, nsym, _opt = struct.unpack_from("<HIIIH", b, 2)
    strtab = symp + nsym * 18
    size = struct.unpack_from("<I", b, strtab)[0]
    if strtab + size != len(b):
        raise ValueError("string table is not at the end of the object")
    d, extra = bytearray(b), bytearray()
    for i, name, _sec, sc, _v in symbols(b):
        if sc == EXTERNAL and name in renames:
            struct.pack_into("<II", d, symp + i * 18, 0, size + len(extra))
            extra += renames[name].encode("latin-1") + b"\0"
    struct.pack_into("<I", d, strtab, size + len(extra))
    return bytes(d + extra)


def members(path):
    """[(member file name, bytes)] of a COFF archive, long names resolved, directories dropped."""
    d = Path(path).read_bytes()
    if d[:8] != b"!<arch>\n":
        raise ValueError("not an archive: %s" % path)
    p, longnames, out = 8, b"", []
    while p + 60 <= len(d):
        h = d[p:p + 60]
        name = h[:16].decode("latin-1").strip()
        size = int(h[48:58])
        body = d[p + 60:p + 60 + size]
        if name == "//":
            longnames = body
        elif name != "/":
            if name.startswith("/") and name[1:].isdigit():
                k = int(name[1:])
                name = longnames[k:longnames.find(b"\0", k)].decode("latin-1")
            out.append((name.rstrip("/").replace("\\", "/").split("/")[-1], body))
        p += 60 + size + (size & 1)
    return out
