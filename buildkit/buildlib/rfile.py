#!/usr/bin/env python3
r"""rfile.py -- a classic Mac resource fork as a list, read and written without a loss: every resource with its attributes, name, map order and data order.

Fork.parse(b).write() is b for a fork that a Resource Manager wrote without a gap; parse() stops at anything it would lose."""
import struct

HEADER = 0x100
NO_NAME = 0xffff
kAppleDouble = 0x00051607
kResourceForkEntry = 2


def resource_fork(b):
    if struct.unpack('>I', b[:4])[0] != kAppleDouble:
        return b
    for i in range(struct.unpack('>H', b[24:26])[0]):
        kind, at, size = struct.unpack('>III', b[26 + 12 * i:38 + 12 * i])
        if kind == kResourceForkEntry:
            return b[at:at + size]
    raise ValueError('no resource fork in the AppleDouble file')


class Res:
    """One resource. `handle` is the long the Resource Manager keeps in the map entry; a file holds what memory held."""

    def __init__(self, kind, rid, data, attrs=0, name=None, handle=0):
        self.kind, self.rid, self.data, self.attrs, self.name, self.handle = kind, rid, data, attrs, name, handle

    @property
    def key(self):
        return self.kind, self.rid

    def __repr__(self):
        return '%s %d' % (self.kind.decode('mac_roman'), self.rid)


class Fork:
    """`map` is the list in the map's order, `data` the same resources in the order of their bytes.

    next_map, ref_num and map_attrs are three fields of the open file's map in memory, which stay in the file."""

    def __init__(self, resources=(), data=None, next_map=0, ref_num=0, map_attrs=0):
        self.map = list(resources)
        self.data = list(self.map if data is None else data)
        self.next_map, self.ref_num, self.map_attrs = next_map, ref_num, map_attrs

    def get(self, kind, rid):
        return next((r for r in self.map if r.key == (kind, rid)), None)

    def add(self, r):
        """As AddResource: behind the last of its type, a new type behind the others."""
        at = [i for i, x in enumerate(self.map) if x.kind == r.kind]
        self.map.insert(at[-1] + 1 if at else len(self.map), r)
        self.data.append(r)

    def remove(self, r):
        self.map = [x for x in self.map if x is not r]
        self.data = [x for x in self.data if x is not r]

    @classmethod
    def parse(cls, b):
        b = resource_fork(b)
        data, rmap, dlen, mlen = struct.unpack_from('>IIII', b, 0)
        if not any(b[rmap:rmap + 16]):      # a linker leaves the map's copy of the header to the Resource Manager
            b = b[:rmap] + b[:16] + b[rmap + 16:]
        if b[rmap:rmap + 16] != b[:16] or any(b[16:data]) or data != HEADER or data + dlen != rmap or rmap + mlen != len(b):
            raise ValueError('not a plain resource fork')
        out = cls()
        out.next_map, out.ref_num, out.map_attrs, types, names = struct.unpack_from('>IHHHH', b, rmap + 16)
        types += rmap
        names += rmap
        at, refs, named = {}, types + 2 + 8 * struct.unpack_from('>h', b, types)[0] + 8, names
        for i in range(struct.unpack_from('>h', b, types)[0] + 1):
            kind, last, off = struct.unpack_from('>4sHH', b, types + 2 + 8 * i)
            if types + off != refs:
                raise ValueError('reference lists out of order')
            refs += 12 * (last + 1)
            for k in range(last + 1):
                rid, noff, where, handle = struct.unpack_from('>hHII', b, types + off + 12 * k)
                name = None
                if noff != NO_NAME:
                    if names + noff != named:
                        raise ValueError('names out of order')
                    name = b[named + 1:named + 1 + b[named]]
                    named += 1 + len(name)
                p = data + (where & 0xffffff)
                n, = struct.unpack_from('>I', b, p)
                r = Res(kind, rid, b[p + 4:p + 4 + n], where >> 24, name, handle)
                out.map.append(r)
                at[id(r)] = p
        out.data = sorted(out.map, key=lambda r: at[id(r)])
        if refs != names or named != len(b) or out.write() != b:
            raise ValueError('a gap in the map or the data')
        return out

    def write(self):
        body, at = bytearray(), {}
        for r in self.data:
            at[id(r)] = len(body)
            body += struct.pack('>I', len(r.data)) + r.data
        kinds = []
        for r in self.map:
            if not kinds or kinds[-1][0] != r.kind:
                kinds.append((r.kind, []))
            kinds[-1][1].append(r)
        types, refs, names = bytearray(struct.pack('>h', len(kinds) - 1)), bytearray(), bytearray()
        for kind, rs in kinds:
            types += struct.pack('>4sHH', kind, len(rs) - 1, 2 + 8 * len(kinds) + len(refs))
            for r in rs:
                noff = NO_NAME
                if r.name is not None:
                    noff = len(names)
                    names += bytes([len(r.name)]) + r.name
                refs += struct.pack('>hHII', r.rid, noff, r.attrs << 24 | at[id(r)], r.handle)
        head = 28
        tail = types + refs + names
        top = struct.pack('>IIII', HEADER, HEADER + len(body), len(body), head + len(tail))
        fields = struct.pack('>IHHHH', self.next_map, self.ref_num, self.map_attrs, head, head + len(types) + len(refs))
        return top + bytes(HEADER - 16) + bytes(body) + top + fields + bytes(tail)
