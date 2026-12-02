"""tests for match/src/nj_cnk_simple_vertex.c (tools/difftest.py; match/GUIDE.md says how they are written).

The Simple vertex routines get the single light (8C11EFBC) and read the list's state after it (8C11EFD0: the count, the
vertices, the buffer and its store-queue address); the test sets those, the screen, and the XMTRX (random entries so that
zn is on both sides of 1.0; some calls the identity and a vertex with zn exactly 1.0, where the two near tests differ), and
gives a 32-byte aligned buffer in the arena for the entries (the store queue is not RAM to the interpreter). The normals
are random (so the lighting is of both signs); the light's direction and intensity are random."""
import struct

import sh4
from nj_matrix import _xmtrx, _state

COUNTS = {}

LIGHT, VLIST, SCREEN = 0x8C11EFBC, 0x8C11EFD0, 0x8C11EB08


def _fb(f):
    return struct.unpack('<I', struct.pack('<f', f))[0]


def _common(t, stride, normal=False, d8=None, key=0):
    r = t.rng
    c = COUNTS.get(key, 0)
    COUNTS[key] = c + 1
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
        v = [_fb(r.uniform(-20, 20)) for _ in range(3)]
        if exact and j == 0:
            v[2] = _fb(-1.0)
        if normal:
            v += [_fb(r.uniform(-1, 1)) for _ in range(3)]
        while len(v) < stride:
            v.append(r.getrandbits(32))
        if d8 is not None:
            v[d8] = r.getrandbits(32)
        words += v
    src = t.words(words)
    dst = t.buf(32 * n + 64)
    dst += (-dst) % 32
    t.poke32(VLIST, n)
    t.poke32(VLIST + 4, src)
    t.poke32(VLIST + 8, dst)
    t.poke32(VLIST + 12, dst)
    t.ret = 'r0'
    return [LIGHT]


def njCnkSimpleVertexV(t):
    return _common(t, 3, key=1)


def njCnkSimpleVertexV1(t):
    return _common(t, 4, key=2)


def njCnkSimpleVertexVD8(t):
    return _common(t, 4, d8=3, key=3)


def njCnkSimpleVertexVN(t):
    return _common(t, 6, normal=True, key=4)


def njCnkSimpleVertexVN1(t):
    return _common(t, 7, normal=True, key=5)


def njCnkSimpleVertexVND8(t):
    return _common(t, 7, normal=True, d8=6, key=6)
