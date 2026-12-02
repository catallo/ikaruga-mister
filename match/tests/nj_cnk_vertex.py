"""tests for match/src/nj_cnk_vertex.c (tools/difftest.py; match/GUIDE.md says how they are written).

The Easy vertex routines get the single light (8C11EFBC) and read the list's state after it (8C11EFD0: the count, the
vertices, the buffer and its store-queue address); the test sets those, the screen, and the XMTRX (nj_matrix's wrapper,
random entries so that zn is on both sides of 1.0), and gives a buffer in the arena for the entries (the store queue
is not RAM to the interpreter; the routine writes wherever the state says). The buffer's address is any multiple of 16, so
the 32-byte blocks are sent from either half. Every vertex word is random (a float in a sane range, or any bits for
the colour word); the light's intensity is positive (stored negated) and the ambient small, so the intensity is sometimes
below the ambient."""
import struct

import sh4
from nj_matrix import _xmtrx, _state

COUNTS = {}

LIGHT, VLIST, SCREEN = 0x8C11EFBC, 0x8C11EFD0, 0x8C11EB08


def _common(t, stride, normal=False, d8=None):
    r = t.rng
    c = COUNTS.get(stride * 10 + normal + (d8 or 0) * 100, 0)
    COUNTS[stride * 10 + normal + (d8 or 0) * 100] = c + 1
    exact = c % 25 >= 18                # the identity matrix, and a vertex with zn exactly 1.0 (z = -1)
    _xmtrx(t)
    if exact:
        _state['xf'] = [sh4.f2b(1.0 if i % 5 == 0 else 0.0) for i in range(16)]
    for i, f in enumerate((r.uniform(-1, 1), r.uniform(-1, 1), r.uniform(-1, 1), -r.uniform(0.1, 2.0),
                           r.uniform(0.0, 0.5))):
        t.pokef(LIGHT + 4 * i, f)
    for i, f in enumerate((r.uniform(100, 600), -r.uniform(100, 600), r.uniform(100, 600), r.uniform(100, 400))):
        t.pokef(SCREEN + 4 * i, f)
    n = r.randrange(1, 6)
    words = []
    for j in range(n):
        v = [struct.unpack('<I', struct.pack('<f', r.uniform(-20, 20)))[0] for _ in range(3)]
        if exact and j == 0:
            v[2] = struct.unpack('<I', struct.pack('<f', -1.0))[0]
        if normal:
            v += [struct.unpack('<I', struct.pack('<f', r.uniform(-1, 1)))[0] for _ in range(3)]
        while len(v) < stride:
            v.append(r.getrandbits(32))
        if d8 is not None:
            v[d8] = r.getrandbits(32)
        words += v
    src = t.words(words)
    dst = t.buf(16 * n + 32)
    dst += (-dst) % 16 + 16 * r.randrange(0, 2)
    t.poke32(VLIST, n)
    t.poke32(VLIST + 4, src)
    t.poke32(VLIST + 8, dst)
    t.poke32(VLIST + 12, dst)
    t.ret = 'r0'
    return [LIGHT]


def njCnkEasyVertexV(t):
    return _common(t, 3)


def njCnkEasyVertexV1(t):
    return _common(t, 4)


def njCnkEasyVertexVD8(t):
    return _common(t, 4, d8=3)


def njCnkEasyVertexVN(t):
    return _common(t, 6, normal=True)


def njCnkEasyVertexVN1(t):
    return _common(t, 7, normal=True)


def njCnkEasyVertexVND8(t):
    return _common(t, 7, d8=6)
