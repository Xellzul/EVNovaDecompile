"""An installer of NSIS 2.0 beta 1, which 7-Zip cannot read: after a 28-byte header one stream holds the script, then every
file with its length before it. The stream is bzip2 without its magics and checksums; the system's libbz2 decodes each block
once those are put back (all but the checksum: it returns the block, then the error)."""
import ctypes
import ctypes.util
import struct


class Stream(ctypes.Structure):
    _fields_ = [("next_in", ctypes.c_void_p), ("avail_in", ctypes.c_uint), ("in_lo", ctypes.c_uint), ("in_hi", ctypes.c_uint),
                ("next_out", ctypes.c_void_p), ("avail_out", ctypes.c_uint), ("out_lo", ctypes.c_uint), ("out_hi", ctypes.c_uint),
                ("state", ctypes.c_void_p), ("alloc", ctypes.c_void_p), ("free", ctypes.c_void_p), ("opaque", ctypes.c_void_p)]


HEAD = int.from_bytes(b"BZh9" + bytes.fromhex("314159265359") + bytes(4), "big") << 1      # stream, block, checksum, "not randomised"
HEAD_BITS = 8 * 14 + 1
MOST = 1 << 20                              # no block is longer, packed


def blocks(d, at):
    """yield the unpacked blocks of the stream at offset AT of D"""
    bz = ctypes.CDLL(ctypes.util.find_library("bz2") or "libbz2.so.1.0")
    room = 900000 * 52                      # a block after its run lengths: far more than a game's data ever is
    out, bit = ctypes.create_string_buffer(room), 8 * at
    while True:
        byte, skip = divmod(bit, 8)
        n = min(MOST, len(d) - byte)
        bits = int.from_bytes(d[byte:byte + n], "big") & ((1 << (8 * n - skip)) - 1)
        left = 8 * n - skip - 8             # behind the block's marker
        marker = bits >> left
        if marker == 0x17:                  # the end
            return
        if marker != 0x31:
            raise ValueError("no block at bit %d" % bit)
        total = HEAD_BITS + left
        pad = -total % 8
        src = (((HEAD << left) | (bits & ((1 << left) - 1))) << pad).to_bytes((total + pad) // 8, "big")
        buf = ctypes.create_string_buffer(src, len(src))
        s = Stream(next_in=ctypes.cast(buf, ctypes.c_void_p), avail_in=len(src), next_out=ctypes.cast(out, ctypes.c_void_p), avail_out=room)
        if bz.BZ2_bzDecompressInit(ctypes.byref(s), 0, 0):
            raise ValueError("libbz2")
        rc = bz.BZ2_bzDecompress(ctypes.byref(s))
        live = ctypes.c_int.from_address(s.state + 36).value        # DState.bsLive: bits read and not used
        used, size = 8 * s.in_lo - live - HEAD_BITS, s.out_lo
        bz.BZ2_bzDecompressEnd(ctypes.byref(s))
        if rc != -4 or not size:                                     # BZ_DATA_ERROR: the checksum
            raise ValueError("block at bit %d: libbz2 says %d" % (bit, rc))
        bit += 8 + used
        yield ctypes.string_at(out, size)


def find(path, wanted):
    """the first file of the installer that WANTED(size, bytes) accepts"""
    d = open(path, "rb").read()
    at = d.index(b"\xef\xbe\xad\xdeNullsoftInst")
    head, = struct.unpack_from("<I", d, at + 16)
    got, pos = bytearray(), head + 4               # the script has its length before it too
    for b in blocks(d, at + 24):
        got += b
        while len(got) >= pos + 4:
            size, = struct.unpack_from("<I", got, pos)
            if len(got) < pos + 4 + size:
                break
            f = bytes(got[pos + 4:pos + 4 + size])
            if wanted(f):
                return f
            del got[:pos + 4 + size]
            pos = 0
    raise ValueError("%s: the file is not in it" % path)
