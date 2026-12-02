"""tests for match/src/nj_cnk_simple_vnnf.c (tools/difftest.py; match/GUIDE.md says how they are written).

Set up as nj_cnk_simple_vertex.py (light, vlist, screen, XMTRX); the vertices have a word each: the entry index (0 to 3, in
the arena buffer of 4 entries of 8 floats, which has sane floats in it) and a weight. The chunk's head has the flags byte
0 (first), 1 (middle), or another (2 or 3: the last), by the call, and random other bits. The matrix is sometimes the identity with z = -1
vertices (zn exactly 1.0) so the near test is taken both ways."""
import struct

import sh4
from nj_matrix import _xmtrx, _state

COUNTS = {}

LIGHT, VLIST, SCREEN = 0x8C11EFBC, 0x8C11EFD0, 0x8C11EB08
TINY = 0x8C11EF44


def _fb(f):
    return struct.unpack('<I', struct.pack('<f', f))[0]


def njCnkSimpleVertexVNNF(t):
    r = t.rng
    c = COUNTS.get(1, 0)
    COUNTS[1] = c + 1
    kind = (0, 1, 2, 1, 2, 3, 0, 2)[c % 8]
    exact = c % 25 >= 18
    _xmtrx(t)
    if exact:
        _state['xf'] = [sh4.f2b(1.0 if i % 5 == 0 else 0.0) for i in range(16)]
    for i, f in enumerate((r.uniform(-1, 1), r.uniform(-1, 1), r.uniform(-1, 1), -r.uniform(0.1, 2.0),
                           r.uniform(0.0, 0.5))):
        t.pokef(LIGHT + 4 * i, f)
    for i, f in enumerate((r.uniform(100, 600), -r.uniform(100, 600), r.uniform(100, 600), r.uniform(100, 400))):
        t.pokef(SCREEN + 4 * i, f)
    t.pokef(TINY, 1.5259e-5)
    n = r.randrange(1, 6)
    words = []
    for j in range(n):
        v = [_fb(r.uniform(-20, 20)) for _ in range(3)]
        if exact and j == 0:
            v[2] = _fb(-1.0)
        v += [_fb(r.uniform(-1, 1)) for _ in range(3)]
        v.append(r.randrange(0, 4) | r.randrange(0, 65536) << 16)
        words += v
    src = t.words(words)
    buf = t.words([_fb(r.uniform(-20, 20)) for _ in range(32)])
    t.poke32(VLIST, n)
    t.poke32(VLIST + 4, src)
    t.poke32(VLIST + 8, buf)
    t.poke32(VLIST + 12, buf)
    t.ret = 'r0'
    return [LIGHT, kind << 8 | r.getrandbits(8) | r.getrandbits(8) << 16]
