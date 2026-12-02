"""tests for match/src/nj_cnk_mvnnf.c (tools/difftest.py; match/GUIDE.md says how they are written). Set up as nj_cnk_mvertex.py (XMTRX,
the multi-light set, the depth queue, the list, the screen); the vertices have a word each: the entry index (0 to 3, in an arena buffer
of 4 entries of 8 floats with sane floats in it) and a weight. The chunk's head has the flags byte 0 (first), 1 (middle) or another
(2, 3: the last), by the call, and random other bits."""
import struct

import sh4
from nj_matrix import _xmtrx, _state

COUNTS = {}
SET, DQ = 0x8C130A00, 0x8C11EFA8
TINY = 0x8C11EF44


def _f(x):
    return struct.unpack('<I', struct.pack('<f', x))[0]


def _common(t, name):
    r = t.rng
    c = COUNTS.get(name, 0)
    COUNTS[name] = c + 1
    kind = (0, 1, 2, 1, 2, 3, 0, 2)[c % 8]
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
        flags |= 4
    t.poke32(SET + 0x50, flags)
    near = r.uniform(5, 40)
    far = near + r.uniform(5, 60)
    for i, f in enumerate((near, far, 1.0 / (far - near))):
        t.pokef(DQ + 4 * i, f)
    t.pokef(TINY, 1.5259e-5)
    n = r.randrange(1, 5)
    words = []
    for j in range(n):
        v = [_f(r.uniform(-20, 20)) for _ in range(3)]
        if exact and j == 0:
            v[2] = _f(-1.0)
        v += [_f(r.uniform(-1, 1)) for _ in range(3)]
        v.append(r.randrange(0, 4) | r.randrange(0, 65536) << 16)
        words += v
    src = t.words(words)
    buf = t.words([_f(r.uniform(-20, 20)) for _ in range(32)])
    st = t.words([n, src, buf, buf])
    scr = t.values([r.uniform(100, 600), -r.uniform(100, 600), r.uniform(100, 600), r.uniform(100, 400)])
    t.ret = 'r0'
    return [t.f(-5, 5), t.f(-5, 5), t.f(-5, 5), t.f(-5, 5), st, kind << 8 | r.getrandbits(8) | r.getrandbits(8) << 16, scr]


def njCnkEasyMultiVertexVNNF(t):
    return _common(t, 'vnnf')


def njCnkEasyMultiVertexVNNFDepthQueue(t):
    return _common(t, 'vnnfdq')


for _f_ in (njCnkEasyMultiVertexVNNF, njCnkEasyMultiVertexVNNFDepthQueue):
    _f_.calls = 80
