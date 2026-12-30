#!/usr/bin/env python3
r"""mwlinkemu.py -- the stock Mac linker for the 68k, the IDE's plugin `MacOS 68K Linker`, on the command line by mwppcemu.py's stand-in for the IDE.

    python mwlinkemu.py --plugin DIR [-map FILE] [-pref PANEL:OFFSET=HEX].. [-sb NAME[=attributes]] files.. -o OUT.rsrc

The objects and libraries come in link order; -sb opens a segment, as MWLink68K.exe's, or goes on with the one of that name; a file `NAME.rsrc` is a resource file of the project.
DIR holds the plugin, its .rsrc and that install's license.dat. The panels start from the values in PANELS, the IDE's own for a new project
(the `pref` resource of each panel). Files the plugin writes stay in memory until it is done; a resource fork is rfile.Fork."""
import os
import struct
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import mwppcemu as emu  # noqa: E402
import rfile  # noqa: E402

FNF, EOF, RESNF, FNOPN, DUPFN = -43, -39, -192, -38, -48


def panels(out):
    name = os.path.basename(out)
    name = (name[:-5] if name.endswith('.rsrc') else name).encode('mac_roman')
    # version 8 of the panel's TMPL: the panel of this release saves version 9, the IDE hands the linker the older layout
    p = bytearray(198)
    struct.pack_into('>HH', p, 0, 8, 0)
    p[4:5 + len(name)] = bytes([len(name)]) + name
    p[68:76] = b'????APPL'
    struct.pack_into('>IH', p, 76, 384, 0x58c0)      # preferred size in K, SIZE's flags
    p[148:152] = p[184:188] = b'????'
    struct.pack_into('>I', p, 180, 384)              # minimum size
    return {
        '68K Project': p,
        '68K Linker': bytearray.fromhex('0008010000010001010000000100'),
        '68K CodeGen': bytearray.fromhex('0008010200010000000001000000000001000000'),
        '68K Disassembler': bytearray(32),
        'CFM68K': bytearray(64)}


class Opts:
    def __init__(self, argv):
        self.output, self.map, self.nowarn = None, None, False
        self.source, self.segments, self.files, prefs = 'emu.c', [], [], []
        i = seg = 0
        while i < len(argv):
            a = argv[i]
            if a in ('-o', '-map', '-sb', '-pref'):
                i += 1
                v = argv[i]
                if a == '-o':
                    self.output = v
                elif a == '-map':
                    self.map = v
                elif a == '-sb':
                    name, _, at = v.partition('=')
                    seg = next((k for k, s in enumerate(self.segments) if s[0] == name), len(self.segments))
                    if seg == len(self.segments):
                        self.segments.append((name, int(at or '0', 0)))
                else:
                    prefs.append(v)
            else:
                self.files.append((a, seg))
            i += 1
        self.segments = self.segments or [('Main', 0)]
        self.panels = panels(self.output)
        if self.map:
            self.panels['68K Linker'][10] = 1
        for v in prefs:
            panel, _, rest = v.partition(':')
            at, _, h = rest.partition('=')
            h = bytes.fromhex(h)
            self.panels[panel][int(at, 0):int(at, 0) + len(h)] = h


class File:
    """A file of the emulated volume: its data fork, its resource fork (a Fork once it is opened as one), its Finder information."""

    def __init__(self, name, data=b'', rsrc=b'', info=b'????????'):
        self.name, self.data, self.rsrc, self.info = name, bytearray(data), rsrc, bytearray(info) + bytes(8)


class Bytes:
    """An open fork as bytes."""

    def __init__(self, f, rsrc):
        self.f, self.rsrc, self.at = f, rsrc, 0
        self.b = bytearray(raw(f.rsrc)) if rsrc else f.data

    def close(self):
        if self.rsrc:
            self.f.rsrc = bytes(self.b)


def raw(r):
    return r.write() if isinstance(r, rfile.Fork) else r


class ResFile:
    def __init__(self, f):
        self.f = f
        if not isinstance(f.rsrc, rfile.Fork):
            f.rsrc = rfile.Fork.parse(f.rsrc) if f.rsrc else rfile.Fork()
        self.fork = f.rsrc

    def close(self):
        pass


class Linker(emu.Host):
    PLUGIN = 'MacOS 68K Linker'

    def __init__(self, plugdir, o):
        super().__init__(plugdir, o)
        self.volume = {}
        self.res_error = self.mem_error = 0
        self.loaded, self.owner = {}, {}        # resource: its handle, and back
        self.res_load = True
        self.files, self.text = [], None
        for path, seg in o.files:
            self.files.append((self.take(path), path, seg))
        own = File('plugin', rsrc=self.rsrc)
        self.current = self.newref(ResFile(own))

    # ---------------------------------------------------------------- the volume: every file by its name alone
    def take(self, path):
        name = os.path.basename(path)
        with open(path, 'rb') as f:
            b = f.read()
        if name.endswith('.rsrc'):
            f = File(name, rsrc=rfile.resource_fork(b), info=b'rsrcDoug')
        else:
            f = File(name, b, info=b'MPLFCWIE')
        if name.lower() in self.volume:
            raise SystemExit('two files with the name ' + name)
        self.volume[name.lower()] = f
        return f

    def pstr(self, a):
        n = self.uc.mem_read(a, 1)[0]
        return bytes(self.uc.mem_read(a + 1, n))

    def put_spec(self, a, name):
        n = name.encode('mac_roman')[:63]
        self.uc.mem_write(a, struct.pack('>hI', -1, 2) + bytes([len(n)]) + n + bytes(63 - len(n)))

    def spec(self, a):
        return self.pstr(a + 6).decode('mac_roman')

    def file(self, name):
        return self.volume.get(name.lower())

    def create(self, name, info):
        if self.file(name):
            return DUPFN
        self.volume[name.lower()] = File(name, info=info)
        return 0

    def f_FSMakeFSSpec(self, v, d, pname, spec, *a):
        name = self.pstr(pname).decode('mac_roman') if pname else ''
        name = name.rsplit(':', 1)[-1]
        self.put_spec(spec, name)
        return 0 if self.file(name) else FNF

    def f_HCreate(self, v, d, pname, creator, kind, *a):
        return self.create(self.pstr(pname).decode('mac_roman'), struct.pack('>II', kind, creator))

    def f_HCreateResFile(self, v, d, pname, *a):
        name = self.pstr(pname).decode('mac_roman')
        self.create(name, bytes(8))
        self.res_error = 0

    def open_fork(self, name, pref, rsrc):
        f = self.file(name)
        if not f:
            return FNF
        self.w16(pref, self.newref(Bytes(f, rsrc)))
        return 0

    def f_HOpen(self, v, d, pname, perm, pref, *a):
        return self.open_fork(self.pstr(pname).decode('mac_roman'), pref, False)

    f_HOpenDF = f_HOpen

    def opened(self, ref):
        return self.refs.get(emu._s16(ref))

    def f_FSClose(self, ref, *a):
        x = self.refs.pop(emu._s16(ref), None)
        if not x:
            return FNOPN
        x.close()
        return 0

    def f_FSRead(self, ref, pcount, buf, *a):
        x, n = self.opened(ref), self.r32(pcount)
        d = bytes(x.b[x.at:x.at + n])
        self.uc.mem_write(buf, d)
        x.at += len(d)
        self.w32(pcount, len(d))
        return 0 if len(d) == n else EOF

    def put(self, x, d):
        if len(x.b) < x.at:
            x.b += bytes(x.at - len(x.b))
        x.b[x.at:x.at + len(d)] = d
        x.at += len(d)

    def f_FSWrite(self, ref, pcount, buf, *a):
        self.put(self.opened(ref), bytes(self.uc.mem_read(buf, self.r32(pcount))))
        return 0

    def f_GetEOF(self, ref, p, *a):
        self.w32(p, len(self.opened(ref).b))
        return 0

    def f_PBHGetFInfoSync(self, pb, *a):
        f = self.file(self.pstr(self.r32(pb + 18)).decode('mac_roman'))
        self.w16(pb + 16, 0 if f else FNF)
        if not f:
            return FNF
        self.uc.mem_write(pb + 32, bytes(f.info))
        self.uc.mem_write(pb + 72, bytes(8))
        return 0

    def f_PBHGetVInfoSync(self, pb, *a):
        self.w16(pb + 16, 0)
        return 0

    # ---------------------------------------------------------------- memory
    def f_NewHandle(self, n, *a):
        self.mem_error = 0
        return self.hnew(n)

    f_NewHandleClear = f_NewHandle

    def f_TempNewHandle(self, n, perr, *a):
        self.w16(perr, 0)
        return self.hnew(n)

    def f_DisposeHandle(self, h, *a):
        self.hfree(h)

    def f_GetHandleSize(self, h, *a):
        return self.hsize(h)

    def f_SetHandleSize(self, h, n, *a):
        self.hresize(h, n)

    def f_HLock(self, *a):
        return None

    f_HLockHi = f_HUnlock = f_HPurge = f_HSetState = f_HLock

    def f_MemError(self, *a):
        return self.mem_error

    f_LMGetMemErr = f_MemError

    def bytes_of(self, h):
        return bytes(self.uc.mem_read(self.r32(h), self.hsize(h)))

    def f_BlockMoveData(self, src, dst, n, *a):
        if n:
            self.uc.mem_write(dst, bytes(self.uc.mem_read(src, n)))

    f_BlockMove = f_BlockMoveData

    def f_c2pstrcpy(self, dst, src, *a):
        b = self.cstr(src).encode('mac_roman')[:255]
        self.uc.mem_write(dst, bytes([len(b)]) + b)

    def f_p2cstrcpy(self, dst, src, *a):
        self.uc.mem_write(dst, self.pstr(src) + b'\0')

    def f_DebugStr(self, p, *a):
        raise emu.CompileFailed('DebugStr: ' + self.pstr(p).decode('mac_roman'))

    def f_ExitToShell(self, *a):
        raise emu.CompileFailed('ExitToShell')

    # ---------------------------------------------------------------- resources
    def fork(self):
        return self.refs[self.current].fork

    def handle(self, r):
        if r is None:
            self.res_error = 0 if self.res_load else RESNF
            return 0
        self.res_error = 0
        if id(r) not in self.loaded:
            h = self.hnew(len(r.data) if self.res_load else 0)
            if self.res_load:
                self.uc.mem_write(self.r32(h), r.data)
            self.loaded[id(r)], self.owner[h] = h, r
        return self.loaded[id(r)]

    def f_SetResLoad(self, on, *a):
        self.res_load = bool(on & 0xff)

    def f_ResError(self, *a):
        return self.res_error

    def f_CurResFile(self, *a):
        return self.current

    def f_UseResFile(self, ref, *a):
        self.current = emu._s16(ref)
        self.res_error = 0

    def open_res(self, name):
        f = self.file(name)
        if not f:
            self.res_error = FNF
            return -1
        if not f.rsrc and not isinstance(f.rsrc, rfile.Fork) and f.data:
            self.res_error = EOF
            return -1
        self.res_error = 0
        self.current = self.newref(ResFile(f))
        return self.current

    def f_HOpenResFile(self, v, d, pname, *a):
        return self.open_res(self.pstr(pname).decode('mac_roman'))

    def f_CloseResFile(self, ref, *a):
        x = self.refs.pop(emu._s16(ref), None)
        self.res_error = 0
        if x:
            for r in x.fork.map:
                h = self.loaded.pop(id(r), None)
                if h and not any(y is r for y in x.fork.data):
                    self.place(x.fork, r, self.bytes_of(h))
                self.place(x.fork, r)
                if h:
                    self.owner.pop(h)
                    self.hfree(h)
        if self.current == emu._s16(ref):
            self.current = max(self.refs) if self.refs else 0

    def f_Count1Resources(self, kind, *a):
        return sum(r.kind == struct.pack('>I', kind) for r in self.fork().map)

    def f_Get1Resource(self, kind, rid, *a):
        return self.handle(self.fork().get(struct.pack('>I', kind), emu._s16(rid)))

    def f_LoadResource(self, h, *a):
        self.res_error = 0
        r = self.owner.get(h)
        if r and not self.hsize(h):
            self.hresize(h, len(r.data))
            self.uc.mem_write(self.r32(h), r.data)

    def forget(self, h):
        r = self.owner.pop(h, None)
        if r:
            self.loaded.pop(id(r))
        return r

    def f_DetachResource(self, h, *a):
        self.res_error = 0 if self.forget(h) else RESNF

    def f_ReleaseResource(self, h, *a):
        self.res_error = 0
        if self.forget(h):
            self.hfree(h)

    def f_AddResource(self, h, kind, rid, pname, *a):
        name = self.pstr(pname) if pname else b''
        r = rfile.Res(struct.pack('>I', kind), emu._s16(rid), self.bytes_of(h), 0, name or None)
        fork = self.fork()
        fork.add(r)
        fork.data.remove(r)     # its bytes reach the file with WriteResource, or in the map's order when the file is closed
        self.loaded[id(r)], self.owner[h] = h, r
        self.res_error = 0

    def f_WriteResource(self, h, *a):
        r = self.owner.get(h)
        self.res_error = 0
        if r:
            self.place(self.fork(), r, self.bytes_of(h))

    def place(self, fork, r, data=None):
        if data is not None:
            r.data = data
        if not any(x is r for x in fork.data):
            fork.data.append(r)

    def f_GetResAttrs(self, h, *a):
        self.res_error = 0
        return self.owner[h].attrs

    def f_SetResAttrs(self, h, attrs, *a):
        self.res_error = 0
        self.owner[h].attrs = attrs & 0xff

    def f_GetIndString(self, dst, sid, i, *a):
        s = emu.str_resource(self.rsrc, emu._s16(sid), emu._s16(i)) or b''
        self.uc.mem_write(dst, bytes([len(s)]) + s)

    # ---------------------------------------------------------------- the IDE
    def panel(self, name):
        return self.o.panels.get(name)

    def f_CWGetProjectFile(self, ctx, spec, *a):
        self.put_spec(spec, 'emu.mcp')
        return 0

    def f_CWGetProjectFileCount(self, ctx, p, *a):
        self.w32(p, len(self.files))
        return 0

    def f_CWGetFileInfo(self, ctx, which, check, p, *a):
        if which >= len(self.files):
            return 8
        f, path, seg = self.files[which]
        resource = f.name.endswith('.rsrc')
        self.uc.mem_write(p, bytes(138))
        self.put_spec(p, f.name)
        self.uc.mem_write(p + 74, struct.pack('>hBBB', seg + 1, not resource, 0, resource))
        self.w16(p + 118, which + 1)
        self.uc.mem_write(p + 122, bytes(f.info[:8]))
        return 0

    def f_CWGetSegmentInfo(self, ctx, which, p, *a):
        if not 1 <= which <= len(self.o.segments):
            return 8
        name, attrs = self.o.segments[which - 1]
        self.uc.mem_write(p, name.encode('mac_roman').ljust(32, b'\0') + struct.pack('>H', attrs))
        return 0

    def f_CWGetOutputFileDirectory(self, ctx, spec, *a):
        self.put_spec(spec, '')
        return 0

    def f_CWGetCallbackOSError(self, ctx, p, *a):
        self.w16(p, 0)
        return 0

    def f_CWOSAlert(self, ctx, msg, err, *a):
        self.errors += 1
        print('Error: %s (%d)' % (self.cstr(msg), emu._s16(err)))
        return 0

    f_CWOSErrorMessage = f_CWOSAlert

    def f_CWAlert(self, ctx, *msgs):
        self.errors += 1
        print('Error:', ' '.join(self.cstr(m) for m in msgs[:4] if m))
        return 0

def main(argv=None):
    argv = list(sys.argv[1:] if argv is None else argv)
    i = argv.index('--plugin')
    plugdir = argv[i + 1]
    del argv[i:i + 2]
    o = Opts(argv)
    h = Linker(plugdir, o)
    before = set(h.volume)
    try:
        r = h.run()
    except emu.CompileFailed as e:
        print('mwlinkemu:', e, file=sys.stderr)
        return 2
    new = [f for k, f in h.volume.items() if k not in before]
    if r or h.errors:
        print('mwlinkemu: result %d, %d errors, files %s' % (r, h.errors, [f.name for f in new]), file=sys.stderr)
        return 1
    want = os.path.basename(o.output)
    want = want[:-5] if want.endswith('.rsrc') else want
    for f in new:
        if f.name != want:
            base = os.path.join(os.path.dirname(o.output), f.name)
            for b, ext in ((bytes(f.data), ''), (raw(f.rsrc), '.rsrc')):
                if b:
                    with open(o.map if o.map and f.name.lower().endswith('.map') and not ext else base + ext, 'wb') as g:
                        g.write(b)
            continue
        base = os.path.join(os.path.dirname(o.output), want)
        if f.data:
            with open(base, 'wb') as g:
                g.write(f.data)
        with open(base + '.rsrc', 'wb') as g:
            g.write(raw(f.rsrc))
        h.stored = True
    if o.map and h.text:
        with open(o.map, 'wb') as g:
            g.write(h.text)
    return 0 if h.stored else 1


if __name__ == '__main__':
    sys.exit(main())
