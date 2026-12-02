"""Read the data sectors of a CD/GD-ROM CHD (v5): hunks compressed cdlz or cdzl, stored, or copies
of another hunk. Audio (cdfl) hunks are not read: nothing here needs the audio track."""
import lzma
import re
import struct
import zlib

FRAME = 2448  # a sector and its subcode
SECTOR = 2352


class Bits:
    def __init__(self, data):
        self.v, self.n, self.pos = int.from_bytes(data, "big"), len(data) * 8, 0

    def read(self, k):
        self.pos += k
        sh = self.n - self.pos
        return (self.v << -sh if sh < 0 else self.v >> sh) & ((1 << k) - 1)


def huffman(bits, count=16):
    """The map's Huffman decoder: {(length, code): symbol}"""
    lens = []
    while len(lens) < count:
        v = bits.read(4)
        if v != 1:
            lens.append(v)
        elif (v := bits.read(4)) == 1:
            lens.append(1)
        else:
            lens += [v] * (bits.read(4) + 3)
    histo = [0] * 33
    for n in lens[:count]:
        histo[n] += 1
    cur = 0
    for n in range(32, 0, -1):
        histo[n], cur = cur, (cur + histo[n]) >> 1
    table = {}
    for sym, n in enumerate(lens[:count]):
        if n:
            table[(n, histo[n])] = sym
            histo[n] += 1
    return table


def decode(bits, table):
    code = 0
    for n in range(1, 33):
        code = code << 1 | bits.read(1)
        if (n, code) in table:
            return table[(n, code)]
    raise ValueError("bad Huffman code")


class CHD:
    def __init__(self, path):
        self.f = open(path, "rb")
        h = self.f.read(124)
        assert h[:8] == b"MComprHD" and struct.unpack_from(">I", h, 12)[0] == 5, "not a CHD v5"
        self.codecs = [h[16 + 4 * i:20 + 4 * i] for i in range(4)]
        self.logical, mapoff, self.metaoff, self.hunkbytes, _ = struct.unpack_from(">QQQII", h, 32)
        self.sha1 = h[84:104]  # of the raw data and metadata
        self.count = -(-self.logical // self.hunkbytes)
        self.frames = self.hunkbytes // FRAME
        self.map = self.read_map(mapoff)

    def read_map(self, off):
        self.f.seek(off)
        raw = self.f.read(16)
        size, first = struct.unpack_from(">I", raw)[0], int.from_bytes(raw[4:10], "big")
        lenbits, selfbits = raw[12], raw[13]
        bits = Bits(self.f.read(size))
        table = huffman(bits)
        kinds, last, rep = [], 0, 0
        while len(kinds) < self.count:
            if rep:
                kinds.append(last)
                rep -= 1
                continue
            v = decode(bits, table)
            if v == 7:
                kinds.append(last)
                rep = 2 + decode(bits, table)
            elif v == 8:
                kinds.append(last)
                rep = 2 + 16 + (decode(bits, table) << 4) + decode(bits, table)
            else:
                kinds.append(last := v)
        out, cur, last_self = [], first, 0
        for kind in kinds:
            if kind in (0, 1, 2, 3, 4):  # compressed with codec 0-3, or stored
                n = bits.read(lenbits) if kind < 4 else self.hunkbytes
                out.append((kind, cur, n))
                cur += n
                bits.read(16)  # CRC
            elif kind in (5, 9, 10):  # a copy of another hunk: given, the last again, or the next
                last_self = bits.read(selfbits) if kind == 5 else last_self + (kind == 10)
                out.append((5, last_self, 0))
            else:
                raise ValueError("parent CHDs are not supported")
        return out

    def tracks(self):
        """[(number, type, first CHD frame, frames)]: each track is padded to 4 frames in the CHD"""
        out, at, off = [], 0, self.metaoff
        while off:
            self.f.seek(off)
            hdr = self.f.read(16)
            data = self.f.read(int.from_bytes(hdr[5:8], "big"))
            off = struct.unpack_from(">Q", hdr, 8)[0]
            if hdr[:4] in (b"CHGD", b"CHT2", b"CHTR"):
                m = dict(re.findall(r"(\w+):(\S+)", data.rstrip(b"\0").decode()))
                out.append((int(m["TRACK"]), m["TYPE"], at, int(m["FRAMES"])))
                at += -(-int(m["FRAMES"]) // 4) * 4
        return out

    def hunk(self, n):
        kind, off, size = self.map[n]
        if kind == 5:
            return self.hunk(off)
        self.f.seek(off)
        src = self.f.read(size)
        if kind == 4:
            return src
        codec = self.codecs[kind]
        if codec not in (b"cdlz", b"cdzl"):
            raise ValueError(f"hunk {n}: codec {codec!r} is not read")
        eccbytes = (self.frames + 7) // 8
        lenbytes = 2 if self.hunkbytes < 65536 else 3
        at = eccbytes + lenbytes
        base = int.from_bytes(src[eccbytes:at], "big")
        if codec == b"cdzl":
            sectors = zlib.decompressobj(-15).decompress(src[at:at + base])
        else:
            sectors = lzma.LZMADecompressor(lzma.FORMAT_RAW, filters=[{
                "id": lzma.FILTER_LZMA1, "dict_size": 1 << 26, "lc": 3, "lp": 0, "pb": 2}]
            ).decompress(src[at:at + base], self.frames * SECTOR)
        assert len(sectors) == self.frames * SECTOR, f"hunk {n}: short"
        return sectors  # the sectors alone: sync and ECC are not rebuilt, the subcode not kept

    def user_data(self, frame, count):
        """count MODE1 sectors' 2048 bytes of user data, from CHD frame frame on"""
        out = bytearray()
        for h in range(frame // self.frames, (frame + count - 1) // self.frames + 1):
            data = self.hunk(h)
            for i in range(self.frames):
                if frame <= h * self.frames + i < frame + count:
                    out += data[i * SECTOR + 16:i * SECTOR + 16 + 2048]
        return bytes(out)
