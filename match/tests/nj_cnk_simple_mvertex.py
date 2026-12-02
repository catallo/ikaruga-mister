"""tests for match/src/nj_cnk_simple_mvertex.c (tools/difftest.py; match/GUIDE.md says how they are written).

The routines get the list's state (count, vertices, the buffer, its store-queue address: four words in the arena) and the
screen (xad, yad, cx, cy). The test sets the XMTRX (nj_matrix's wrapper, random entries so that zn is on both sides of
1.0; or the identity with a vertex at z = -1, so that zn is exactly 1.0), the Simple multi-light set (nj_mat_b at 8C130B20:
the flags at 0x50, the lights' view-space records from 0x60) and the depth queue (8C11EFA8). The flags are one to six lights,
each on or off, a direction or a point, the last marked; a point light is in and out of its near distance and beyond its far
one. Every vertex word is random: a float in a sane range, any bits for the diffuse colour. The buffer is in the arena, a
multiple of 32, and the 64-byte records are laid from its start.

The weighted (NF) forms: nj_tiny is zero in the disc's image (the game sets it when it starts), so the test pokes it. The
entries are the buffer's, filled with values of a sane range: the entries of a real chunk are written by its first part
before the last one reads them, and with 1e37-sized junk in them the last part's lights disagree with the game (the
product of the junk overflows differently in our compiled arithmetic), which no chunk produces.

Every pattern (exact or not, the flags, the head's flag byte) is drawn from the seeded rng: a second run of a call (the
fmac-rounded one, difftest's) must see the same inputs."""
import struct

import sh4
from nj_matrix import _xmtrx, _state

COUNTS = {}
SET, DQ, TINY = 0x8C130B20, 0x8C11EFA8, 0x8C11EF44


def _f(x):
    return struct.unpack('<I', struct.pack('<f', x))[0]


def _common(t, name, normal_words, d8, dq):
    r = t.rng
    c = r.randrange(1 << 20)                  # the pattern: from the seeded rng, so a second run of a call gets the same one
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
    t.poke32(DQ + 12, 1 if dq else 0)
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
    dst = t.buf(64 * n + 64)
    dst += (-dst) % 32
    st = t.words([n, src, dst, dst])
    scr = t.values([r.uniform(100, 600), -r.uniform(100, 600), r.uniform(100, 600), r.uniform(100, 400)])
    t.ret = 'r0'
    return [t.f(-5, 5), t.f(-5, 5), t.f(-5, 5), t.f(-5, 5), st, scr]


def njCnkSimpleMultiVertexVN(t):
    return _common(t, 'vn', 6, False, False)


def njCnkSimpleMultiVertexVND8(t):
    return _common(t, 'vnd8', 7, True, False)


def njCnkSimpleMultiVertexVNDepthQueue(t):
    return _common(t, 'vndq', 6, False, True)


def njCnkSimpleMultiVertexVND8DepthQueue(t):
    return _common(t, 'vnd8dq', 7, True, True)


def _nf(t, dq):
    """the weighted form: the source's word is the buffer entry's index (low 16 bits, signed: a few are negative or past the
    end of the buffer's eight) and its weight (high 16 bits); the head's flag byte is 0, 1 or the last part's (2 to 4)"""
    r = t.rng
    c = r.randrange(1 << 20)
    _xmtrx(t)
    t.pokef(TINY, r.uniform(0.001, 0.02))      # nj_tiny is zero in the disc's image: the game sets it when it starts
    t.poke32(DQ + 12, 1 if dq else 0)
    nl = r.randrange(1, 7)
    flags = 0
    for i in range(nl):
        mode = (c + i) % 4 if c % 3 else r.randrange(4)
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
    t.poke32(SET + 0x50, flags)
    near = r.uniform(5, 40)
    far = near + r.uniform(5, 60)
    for i, f in enumerate((near, far, 1.0 / (far - near))):
        t.pokef(DQ + 4 * i, f)
    n = r.randrange(1, 5)
    words = []
    for j in range(n):
        v = [_f(r.uniform(-20, 20)) for _ in range(3)]
        if c % 40 >= 33 and j == 0:
            v[2] = _f(-1.0)
        v += [_f(r.uniform(-1, 1)) for _ in range(3)]
        idx = r.choice((0, 1, 2, 3, -1, 5))
        wt = r.randrange(-3, 4)
        v.append(((wt & 0xFFFF) << 16) | (idx & 0xFFFF))
        words += v
    src = t.words(words)
    dst = t.values([r.uniform(-30, 30) for _ in range(16 * 8 + 16)])
    dst += (-dst) % 32
    st = t.words([n, src, dst, dst])
    scr = t.values([r.uniform(100, 600), -r.uniform(100, 600), r.uniform(100, 600), r.uniform(100, 400)])
    head = ((c % 3) << 8) | 0x2C
    if c % 5 == 4:
        head = (r.randrange(256) << 8) | 0x2C
    t.ret = 'r0'
    return [t.f(-5, 5), t.f(-5, 5), t.f(-5, 5), t.f(-5, 5), st, head, scr]


def njCnkSimpleMultiVertexVNNF(t):
    return _nf(t, False)


def njCnkSimpleMultiVertexVNNFDepthQueue(t):
    return _nf(t, True)


SIGS = {}
for _f_ in (njCnkSimpleMultiVertexVN, njCnkSimpleMultiVertexVND8, njCnkSimpleMultiVertexVNDepthQueue,
            njCnkSimpleMultiVertexVND8DepthQueue, njCnkSimpleMultiVertexVNNF, njCnkSimpleMultiVertexVNNFDepthQueue):
    _f_.calls = 80
