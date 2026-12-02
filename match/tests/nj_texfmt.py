"""tests for match/src/nj_texfmt.c (tools/difftest.py; match/GUIDE.md says how they are written).

njLoadPvrHeader walks chunks the test builds in memory (GBIX, PVRT, or a tag it does not know); its copy of the
header is syMemCopy, which runs deep. njCheckTextureFormatLow runs deep too: its texture size is njTextureSizeAddDummy's,
which the game's own code computes from the surface it is given. The cases are chosen by the call's number, so
each path of both routines runs within the 25 calls."""
import struct

PVRT, GBIX = 0x54525650, 0x58494247
M = 0xFFFFFFFF
SIGS = {}

KINDS = (0x0, 0x100, 0x200, 0x300, 0x400, 0x500, 0x600, 0x700, 0x800, 0x900, 0xA00, 0xB00, 0xD00, 0x1000,
         0x1100, 0x1200, 0x1300, 0x1400, 0x1500, 0x1600, 0x1700)
SIZES = (8, 0x10, 0x20, 0x40, 0x80, 0x100, 0x200, 0x400, 0x1000)     # the last is none the format has

_SEEN = {}


def _case(name, t, n):
    """the number of this call of the test (the run's seed gives it, so a repeated run takes the same cases)"""
    key = t.rng.getstate()[1][:4]
    seen = _SEEN.setdefault(name, [])
    if key not in seen:
        seen.append(key)
    return seen.index(key) % n


# the GBIX chunks each case has before its PVRT (size, as written: its low two bits are not used); case 4 has a
# tag that is none of them
CHUNKS = ([], [8], [8, 7], [0x0C, 4], None)


def njLoadPvrHeader(t):
    """the chunks: none, one or two GBIX (sizes with and without low bits), or an unknown tag (0 back, texerr 4);
    the global index pointer given or NULL"""
    k = _case('njLoadPvrHeader', t, 25)
    mode = k % 5
    gi_null = (k // 5) % 2 == 0
    gi = t.rng.getrandbits(32)
    blob = b''
    if CHUNKS[mode] is None:
        blob = struct.pack('<I', t.rng.getrandbits(32) | 0x01010101) + bytes(8)
    for size in CHUNKS[mode] or ():
        payload = bytes(t.rng.getrandbits(8) for _ in range((size & ~3) - 4)) if size & ~3 >= 4 else b''
        blob += struct.pack('<III', GBIX, size, gi) + payload
    blob += struct.pack('<II', PVRT, 8) + struct.pack('<IHH', t.rng.getrandbits(32), t.rng.getrandbits(16),
                                                       t.rng.getrandbits(16))
    blob += bytes(t.rng.getrandbits(8) for _ in range(8))
    t.ret = 'r0'
    return [t.buf(8), 0 if gi_null else t.buf(4), t.bytes(blob)]


def njCheckTextureFormatLow(t):
    """each surface kind once in 21 calls (the 4 more repeat with other pixel formats), the pixel format 0 to 5 (5
    is none of them), the sizes from the list with the last none of them, the width equal to the height or not"""
    k = _case('njCheckTextureFormatLow', t, 25)
    kind = KINDS[k % len(KINDS)]
    fmt = k % 6
    w = SIZES[k % len(SIZES)]
    h = w if k % 3 == 0 else SIZES[(k + k // 3) % len(SIZES)]
    t.ret = 'r0'
    return [t.buf(0x20), w, h, kind | fmt]
