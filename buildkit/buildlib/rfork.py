"""The resource fork of an old Mac version's `EV Nova` put together: the 68k program built here, the program's own small resources
from the text below, and the rest (pictures, dialogs, texts, icons) and the order of all from the user's copy."""
import struct

from . import rfile
from .host import BuildError
from .macppc import LAYOUT, container_len

ALIGN = 16      # of the data fork's containers
# cfrg 0 members in resource order: name, usage (0 import library, 1 application), application stack size. Project settings.
MEMBERS = [('FATCarbon 1.5.1', 1, 0x25800), ('EV Nova.ppc', 0, 0), ('EV Nova.carbon', 0, 0), ('RezLib', 0, 0)]

PROGRAM = (b'CODE', b'DATA', b'LDEF')
SIGNATURE = b'N\x9av\x8a'       # "Növä" in Mac Roman: the creator of every file of the game
CFRG, CODE1 = (b'cfrg', 0), (b'CODE', 1)

# What the original's files hold of the machine that made them. No source says it, so it is written down:
#   next map, file reference   two fields of the open file's map in the Resource Manager's memory. 'SORT' stands where the manager
#                              sorted the map by type and id, always together with map attribute 0x80
#   CODE 1, cfrg 0             the addresses of two resources' handles that were still loaded when the map was written
SORT = 0x534f5254
PINS = {
    '1.0.0': (SORT, 0x02f2, 0x1ceeef94, 0x1cee7290),
    '1.0.1': (SORT, 0x05f6, 0x1aed377c, 0x1aed3788),
    '1.0.2': (SORT, 0x026a, 0x19b87e20, 0x19b46b7c),
    '1.0.3': (SORT, 0x01fa, 0x1da5b8e8, 0x1da1b928),
    '1.0.4': (SORT, 0x05fe, 0x1c85c914, 0x1c85c280),
    '1.0.6': (SORT, 0x00ca, 0x1f5c6c2c, 0x1f5c6c1c),
    '1.0.8': (SORT, 0x0336, 0x2002bd08, 0x2002bd68),
    '1.0.9': (0x00081e54, 0x021d, 0x01747860, 0x01747a84),
    '1.0.10': (0x00081128, 0x0363, 0x00081bb8, 0x00081bf8)}
YEAR = {'1.0.0': 2002, '1.0.1': 2002, '1.0.2': 2002, '1.0.3': 2002, '1.0.4': 2003, '1.0.6': 2003, '1.0.8': 2004, '1.0.9': 2005, '1.0.10': 2006}

# The files the Finder shows with an icon of the program: FREF and BNDL's local number, the type, its ICN#. The last came with 1.0.6.
FILES = [(b'APPL', 128), (b'ND\x8at', 130), (b'NGr\xc4', 132), (b'NS\x96d', 131), (b'Np\x95L', 133), (b'Np\xa8\xc4', 138),
         (b'Np\x95f', 135), (b'MPEG', 134), (b'NT\x95t', 136), (b'NSh\x95', 137), (b'NM\x9fs', 134), (b'MooV', 139)]
# The same for Mac OS X, plst 0: icon, name, type
DOCUMENTS = [(129, 'titles', b'NT\x95t'), (130, 'data', b'ND\x8at'), (131, 'sound', b'NS\x96d'), (132, 'graphics', b'NGr\xc4'),
             (133, 'pilot', b'Np\x95L'), (134, 'music', b'NM\x9fs'), (134, 'music', b'MPEG'), (135, 'plug-in', b'Np\x95f'),
             (137, 'ships', b'NSh\x95'), (130, 'preferences', b'Np\xa8\xc4'), (139, 'movie', b'MooV')]
# What is copied from the user's file, {type: ids}: pictures, dialogs and texts, drawn and typed in an editor, which no source holds. Another resource
# that is not made here is an error. The order of all resources, and the names and attributes of these, are the file's too.
ICONS, DIALOGS = range(128, 140), (900, *range(1000, 1010), *range(1011, 1024), 2000, *range(3000, 3006), *range(3100, 3103), 4002, 4003, 4005)
COPIED = {
    b'icns': ICONS, b'ICN#': ICONS, b'icl4': ICONS, b'icl8': ICONS, b'ics#': ICONS, b'ics4': ICONS, b'ics8': ICONS,
    b'PICT': (129, 130, *range(133, 139), 160, 900), b'ppat': (128,), b'CHNK': (950,),
    b'DITL': (128, 131, 901) + DIALOGS, b'DLOG': (130, 4000, 4001, 8011) + DIALOGS, b'ALRT': (128, 131), b'CNTL': (500, 501), b'MENU': (128, 129, 500, 501, 1000),
    b'STR#': (129, 130, 136, 137, 140, 141, 900, 901, 30000), b'STR ': (950, 951, 952), b'TEXT': (1,)}
FONT = {b'FOND': (2020,), b'sfnt': (9295,)}     # the family EV Font, in 1.0.0 and 1.0.1
SIZE_FLAGS = 0x58c0             # suspend and resume events, works in the background, activates its own windows, 32-bit clean, high-level events


def pstr(s):
    b = s.encode('mac_roman')
    return bytes([len(b)]) + b


def vers(ver, long):
    n = [int(x) for x in ver.split('.')]
    revision = n[2] if n[2] < 10 else 0         # one digit of the format: 1.0.10 has none left
    return bytes([n[0], n[1] << 4 | revision, 0x80, 0]) + struct.pack('>H', 0) + pstr(ver) + pstr(long)


def plst(files):
    out = ['<?xml version="1.0" encoding="UTF-8"?>',
           '<!DOCTYPE plist SYSTEM "file://localhost/System/Library/DTDs/PropertyList.dtd">',
           '<plist version="0.9">', '<dict>']

    def key(depth, name, value, tag='string'):
        out.extend(['\t' * depth + '<key>%s</key>' % name, '\t' * depth + '<%s>%s</%s>' % (tag, value, tag)])

    def text(ostype):           # each byte of the type as the character of that number
        return ostype.decode('latin1')
    key(1, 'CFBundleDevelopmentRegion', 'English')
    out.extend(['\t<key>CFBundleDocumentTypes</key>', '\t<array>'])
    for icon, name, ostype in files:
        out.append('\t\t<dict>')
        key(3, 'CFBundleTypeIconFile', icon)
        key(3, 'CFBundleTypeName', 'EV Nova %s file' % name)
        out.extend(['\t\t\t<key>CFBundleTypeOSTypes</key>', '\t\t\t<array>', '\t\t\t\t<string>%s</string>' % text(ostype), '\t\t\t</array>', '\t\t</dict>'])
    out.append('\t</array>')
    key(1, 'CFBundleIconFile', 128)
    key(1, 'CFBundleIdentifier', 'com.ambrosiasw.evnova')
    key(1, 'CFBundleName', 'EV Nova')
    key(1, 'CFBundlePackageType', 'APPL')
    key(1, 'CFBundleSignature', text(SIGNATURE))
    key(1, 'CFBundleVersion', '1.0.0')
    out.extend(['\t<key>LSRequireCarbon</key>', '\t<true/>', '</dict>', '</plist>', ''])
    mark = b'\xff\xfe' if len(files) == len(DOCUMENTS) else b''       # BUG: the mark of UTF-16 before a text in UTF-8, since the movies were added
    return mark + '\n'.join(out).encode('utf-8')


def bndl(files):
    out = SIGNATURE + struct.pack('>HH', 0, 2 - 1)
    for kind, ids in ((b'FREF', range(128, 128 + len(files))), (b'ICN#', [icon for _, icon in files])):
        out += kind + struct.pack('>H', len(files) - 1) + b''.join(struct.pack('>HH', i, rid) for i, rid in enumerate(ids))
    return out


def mbar(*menus):
    return struct.pack('>H%dH' % len(menus), len(menus), *menus)


def cfrg_build(place):
    """cfrg 0 from the layout: PLACE {fragment name: (offset, length)}; the last container's length is 0, `to the end of the fork`."""
    last = max(place.values())[0]
    body = b''
    for name, use, stack in MEMBERS:
        off, ln = place[name]
        m = b'pwpc' + struct.pack('>HBBIIIHBBIIIHH', 0, 0, 0, 0, 0, stack, 0, use, 1, off, 0 if off == last else ln, 0, 0, 0)
        nm = bytes([len(name)]) + name.encode('latin1')
        size = (len(m) + 2 + len(nm) + 3) & ~3
        body += m + struct.pack('>H', size) + nm + bytes(size - len(m) - 2 - len(nm))
    return struct.pack('>IIHH', 0, 0, 0, 1) + bytes(16) + struct.pack('>HH', 0, len(MEMBERS)) + body


def cfrg(fork):
    """cfrg 0 of the data fork FORK, whose containers stand in macppc.py's order"""
    place, at = {}, 0
    for _, name in LAYOUT:
        if fork[at:at + 8] != b'Joy!peff':
            raise BuildError('no container at 0x%x of the data fork' % at)
        n = container_len(fork[at:])
        place[name] = at, n
        at = at + n + -(at + n) % ALIGN
    return cfrg_build(place)


def small(ver, fork):
    """{(type, id): (data, name)} of the resources that say something about the program"""
    late = ver not in ('1.0.0', '1.0.1', '1.0.2', '1.0.3', '1.0.4')
    files = FILES if late else FILES[:-1]
    out = {
        (b'vers', 1): vers(ver, ver),
        (b'vers', 2): vers(ver, '\xa91996-%d Ambrosia Software, Inc.' % YEAR[ver]),
        (b'SIZE', -1): struct.pack('>HII', SIZE_FLAGS, 0x057e4000 if late else 0x04e20000, 0x03a98000),      # preferred and least memory, bytes
        (b'BNDL', 128): bndl(files),
        (b'MBAR', 128): mbar(1000, 128, 129),
        (b'MBAR', 129): mbar(1000),
        (b'hfdr', -5696): struct.pack('>HIHHHHHH', 2, 0, 0, 0, 1, 6, 6, 1),      # Finder help: version, options, proc, variant, one item of 6 bytes: kind 6, a text, number 1
        (b'plst', 0): plst(DOCUMENTS if late else DOCUMENTS[:-1]),
        (b'\x91bug', 128): bytes(64),
        (b'carb', 0): b'',          # its presence alone tells Mac OS X that the program is a Carbon one
        CFRG: cfrg(fork)}
    for i, (kind, _) in enumerate(files):
        out[b'FREF', 128 + i] = kind + struct.pack('>HB', i, 0)
    out = {k: (d, None) for k, d in out.items()}
    out[SIGNATURE, 0] = b'\0', b'Owner resource'
    return out


def copied_line(rs):
    """The log's line on the resources RS that came from the user's file"""
    kinds = {}
    for r in rs:
        kinds.setdefault(r.kind.decode('mac_roman').strip(), []).append(len(r.data))
    return 'copied from your file: %d resources, %d bytes (%s)' % (
        len(rs), sum(len(r.data) for r in rs), ', '.join('%s %d: %d' % (k, len(n), sum(n)) for k, n in sorted(kinds.items(), key=lambda x: x[0].lower())))


def build(ver, code, fork, user):
    """(the Fork, {source: its resources}). CODE, DATA and LDEF from the Fork CODE, cfrg from the bytes FORK, the rest and the order from the Fork USER."""
    next_map, ref_num, h_code, h_cfrg = PINS[ver]
    own, made, count = small(ver, fork), {}, {'program': [], 'small': [], 'copy': []}
    may = {**COPIED, **FONT} if ver in ('1.0.0', '1.0.1') else COPIED
    other = [u for u in user.map if u.kind not in PROGRAM and u.key not in own and u.rid not in may.get(u.kind, ())]
    if other:
        raise BuildError('%s of your file: neither made here nor on the list of what may be copied (COPIED)' % ', '.join(map(repr, other)))
    if {r.key for r in code.map if r.kind in PROGRAM} != {r.key for r in user.map if r.kind in PROGRAM}:
        raise BuildError('the program has other segments than the original')
    if not own.keys() <= {r.key for r in user.map}:
        raise BuildError('the copy misses %s' % sorted(own.keys() - {r.key for r in user.map}))
    for u in user.data:
        if u.kind in PROGRAM:
            src = 'program'
            c = code.get(*u.key)
            r = rfile.Res(u.kind, u.rid, c.data, c.attrs, c.name)
        elif u.key in own:
            src = 'small'
            r = rfile.Res(u.kind, u.rid, own[u.key][0], 0, own[u.key][1])
        else:
            src = 'copy'
            r = rfile.Res(u.kind, u.rid, u.data, u.attrs, u.name)
        made[u.key] = r
        count[src].append(r)
    made[CODE1].handle, made[CFRG].handle = h_code, h_cfrg
    order = list(made.values())
    if next_map == SORT:
        rmap = sorted(order, key=lambda r: r.key)
    else:
        rmap = [made[u.key] for u in user.map]
    return rfile.Fork(rmap, order, next_map, ref_num, 0x80 if next_map == SORT else 0), count


def differences(fork, user):
    """The resources of FORK that are not the user's, as text; the 68k program's first, by its map"""
    out = []
    for r in fork.map:
        u = user.get(*r.key)
        if u is None or (r.data, r.attrs, r.name, r.handle) != (u.data, u.attrs, u.name, u.handle):
            out.append(repr(r))
    return out or ['the map']
