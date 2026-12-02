"""tests for match/src/nj_cnk_mvertex.c (tools/difftest.py; match/GUIDE.md says how they are written).

The routines get the list's state (count, vertices, the buffer, its store-queue address: four words in the arena) and the
screen (xad, yad, cx, cy). The test sets the XMTRX (nj_matrix's wrapper, random entries so that zn is on both sides of
1.0; or the identity with a vertex at z = -1, so that zn is exactly 1.0), the multi-light set (nj_mat_a at 8C130A00: the
flags at 0x50, the lights' view-space records from 0x60) and the depth queue (8C11EFA8). The flags are one to six lights,
each on or off, a direction or a point, the last marked; the lights' distances are such that a point light is in and out of
its near distance and beyond its far one. Every vertex word is random: a float in a sane range, any bits for the
diffuse colour. The buffer is in the arena, a multiple of 32."""
import struct

import sh4
from nj_matrix import _xmtrx, _state

COUNTS = {}
SET, SCREEN, DQ = 0x8C130A00, None, 0x8C11EFA8


def _f(x):
    return struct.unpack('<I', struct.pack('<f', x))[0]


def _common(t, name, normal_words, d8, dq):
    r = t.rng
    c = COUNTS.get(name, 0)
    COUNTS[name] = c + 1
    exact = c % 40 >= 33
    _xmtrx(t)
    if exact:
        _state['xf'] = [sh4.f2b(1.0 if i % 5 == 0 else 0.0) for i in range(16)]
    nl = r.randrange(1, 7)
    flags = 0
    for i in range(nl):
        mode = (c + i) % 4 if c % 3 else r.randrange(4)      # off, direction, point, point
        bits = (0, 1, 3, 3)[mode]
        if r.random() < 0.15:
            bits = r.choice((0, 1, 3))
        flags |= bits << (3 * i)
        base = SET + 0x60 + 0x20 * i
        for k in range(3):
            t.pokef(base + 4 * k, r.uniform(-1, 1) if bits == 1 else r.uniform(-40, 40))
        t.pokef(base + 12, r.uniform(100, 8000))
        t.pokef(base + 16, r.uniform(100, 3000))
        for k in range(3):
            t.pokef(base + 20 + 4 * k, r.uniform(0, 1))
    flags |= 4 << (3 * (nl - 1))
    if c % 7 == 3:
        flags |= 4                       # the first light is the last
    t.poke32(SET + 0x50, flags)
    near = r.uniform(5, 40)
    far = near + r.uniform(5, 60)
    for i, f in enumerate((near, far, 1.0 / (far - near))):
        t.pokef(DQ + 4 * i, f)
    n = r.randrange(1, 5)
    words = []
    for j in range(n):
        v = [_f(r.uniform(-20, 20)) for _ in range(3)]
        if exact and j == 0:
            v[2] = _f(-1.0)
        v += [_f(r.uniform(-1, 1)) for _ in range(3)]
        if d8:
            v.append(r.getrandbits(32))
        words += v
    src = t.words(words)
    dst = t.buf(32 * n + 64)
    dst += (-dst) % 32
    st = t.words([n, src, dst, dst])
    scr = t.values([r.uniform(100, 600), -r.uniform(100, 600), r.uniform(100, 600), r.uniform(100, 400)])
    t.ret = 'r0'
    return [t.f(-5, 5), t.f(-5, 5), t.f(-5, 5), t.f(-5, 5), st, scr]


def njCnkEasyMultiVertexVN(t):
    return _common(t, 'vn', 6, False, False)


def njCnkEasyMultiVertexVND8(t):
    return _common(t, 'vnd8', 7, True, False)


def njCnkEasyMultiVertexVNDepthQueue(t):
    return _common(t, 'vndq', 6, False, True)


def njCnkEasyMultiVertexVND8DepthQueue(t):
    return _common(t, 'vnd8dq', 7, True, True)


for _f_ in (njCnkEasyMultiVertexVN, njCnkEasyMultiVertexVND8, njCnkEasyMultiVertexVNDepthQueue,
            njCnkEasyMultiVertexVND8DepthQueue):
    _f_.calls = 80
