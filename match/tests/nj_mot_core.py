"""tests for match/src/nj_mot_core.c (tools/difftest.py; match/GUIDE.md says how they are written). The routines are
Sega's _njMotionSearchKey, _njGetMotionLinearKeys (and the 16-bit pair): named here without the underscore, which
difftest would skip. The slot in use (8C11F0C8) points at a slot in memory the test makes, filled with junk."""
import struct

CUR = 0x8C11F0C8
SLOT = 0x8C11F038
COUNT = [0]


def _cur(t):
    s = t.buf(0x48)
    t.poke32(CUR, s)
    return s


def njSetNextMotionNodeEx(t):
    s = _cur(t)
    o = s - 0x8CD00000
    node = t.buf(0x100)
    struct.pack_into('<III', t.mem, o, node, t.u32(1, 6) * 4, t.u32(1, 6) * 8)
    return []


def njStartMotionEx(t):
    _cur(t)
    k = t.u32(0, 5)
    mot = 0 if k == 0 else t.words([t.buf(0x40), t.u32(1, 900), t.rng.getrandbits(16) | t.rng.getrandbits(16) << 16])
    if mot:
        o = mot - 0x8CD00000
        inp = t.rng.choice((0x3, 0x43, 0x42, 0x2, 0x83, 0xC2, 0x1))
        struct.pack_into('<IIHH', t.mem, o, t.buf(0x40), t.u32(1, 900), t.rng.getrandbits(16), inp)
    return [mot, t.f(0.0, 900.0)]


def njSetCurMotionInfoPtr(t):
    return [t.buf(0x48)]


def njSetCurMotionInfoSlot(t):
    return [t.u32(0, 1)]


def _keys(t, n, stride, fmt, last=True):
    data, k = b'', t.u32(0, 3)
    for i in range(n):
        data += struct.pack(fmt, k) + bytes(t.rng.randrange(256) for _ in range(stride - struct.calcsize(fmt)))
        k += t.u32(1, 40)
    return t.bytes(data), k


def njMotionSearchKey(t):
    n = t.u32(1, 12)
    stride = t.rng.choice((8, 16, 20))
    keys, end = _keys(t, n, stride, '<I')
    t.ret = 'r0'
    key = t.rng.choice((0, end, t.u32(0, end + 5), t.u32(0, end + 5)))
    return [keys, stride, n, key]


def njGetMotionLinearKeys(t):
    n = t.u32(1, 12)
    stride = t.rng.choice((8, 16, 20))
    keys, end = _keys(t, n, stride, '<I')
    COUNT[0] += 1
    if COUNT[0] % 4 == 0:                    # a key above 2^31: its frame as the unsigned it is
        struct.pack_into('<I', t.mem, keys - 0x8CD00000, 0x80000000 + t.u32(0, 100))
    f = t.f(0.0, end + 5.0)
    if t.rng.random() < 0.15:
        f = t.f(2147483600.0, 2147484000.0)
    if t.rng.random() < 0.15:
        f = t.f(3000000000.0, 3100000000.0)
    return [keys, stride, n, t.buf(4), t.buf(4), t.buf(4), f]


def njMotionSearchKey16(t):
    n = t.u32(1, 12)
    stride = t.rng.choice((4, 8, 12))
    keys, end = _keys(t, n, stride, '<H')
    t.ret = 'r0'
    key = t.rng.choice((0, end, t.u32(0, end + 5), t.u32(0, end + 5)))
    return [keys, stride, n, key]


def njGetMotionLinearKeys16(t):
    n = t.u32(1, 12)
    stride = t.rng.choice((4, 8, 12))
    keys, end = _keys(t, n, stride, '<H')
    f = t.f(0.0, end + 5.0)
    return [keys, stride, n, t.buf(4), t.buf(4), t.buf(4), f]


def njSetMotionCallback(t):
    return [t.u32(0, 0xFFFFFFF)]
