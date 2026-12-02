"""tests for match/src/nj_cnk_easyclip.c (tools/difftest.py; match/GUIDE.md says how they are written). The screen-vertex
buffer has 8 entries (x, y, 1/zn, the fourth word) whose 1/zn is in front (0 to 1), exactly 0 or 1, behind (over 1 or not
above 0); the strips (1 to 3 of 3 to 6 vertices, either sign, indexes 0 to 7, user words 0 to 3 after the third vertex)
are random; the NearClip routines the game's own (in both runs: their scratch is the same), so the screen and the clip
are set too. The blocks go to a 32-byte aligned buffer in the arena."""
import struct

DRAW, CALC = 0x8C11EB84, 0x8C11EB80
CLIP, SCREEN = 0x8C11EB38, 0x8C11EB08
COUNTS = {}


def _k(name, n):
    c = COUNTS.get(name, 0)
    COUNTS[name] = c + 1
    return c % n


def _align(t, n):
    a = t.buf(n + 32)
    return a + (-a) % 32


def _f(x):
    return struct.unpack('<I', struct.pack('<f', x))[0]


def _common(t, k, textured):
    r = t.rng
    t.poke32(DRAW, r.getrandbits(16))
    t.poke32(CALC, r.getrandbits(16))
    for i, f in enumerate((r.uniform(80, 300), r.uniform(0.5, 2.0))):
        t.pokef(CLIP + 4 * i, f)
    xad, yad = r.uniform(100, 600), r.uniform(100, 600)
    for i, f in enumerate((xad, yad, r.uniform(100, 600), r.uniform(100, 400), 1.0 / xad, 1.0 / yad)):
        t.pokef(SCREEN + 4 * i, f)
    t.ret = 'r0'
    words = []
    for _ in range(8):
        ooz = r.choice((r.uniform(0.05, 0.95), r.uniform(0.05, 0.95), 1.0, 0.0, r.uniform(1.05, 3), r.uniform(-1, -0.01)))
        words += [_f(r.uniform(0, 640)), _f(r.uniform(0, 480)), _f(ooz),
                  r.choice((_f(r.uniform(0, 1)), r.getrandbits(32)))]
    vbuf = t.words(words)
    skip = r.randrange(4)
    ns = r.randrange(1, 4)
    out = []
    for _ in range(ns):
        n = r.randrange(3, 7)
        out.append(n if r.random() < 0.5 else -n)
        for j in range(n):
            out.append(r.randrange(0, 8))
            if textured:
                out += [r.randrange(-32768, 32768), r.randrange(-32768, 32768)]
            if j >= 2:
                out += [r.randrange(-32768, 32768) for _ in range(skip)]
    data = t.bytes(struct.pack('<%dh' % len(out), *out))
    return data, vbuf, ns | skip << 14, _align(t, 32 * 60)


def njCnkEasyPolygonClip(t):
    k = _k('p', 60)
    data, vbuf, flags, out = _common(t, k, False)
    return [data, vbuf, flags, out]


def njCnkEasyTextureClip(t):
    k = _k('t', 60)
    data, vbuf, flags, out = _common(t, k, True)
    return [t.f(0.00390625, 0.00390625) if k % 2 else t.f(0.0009765625, 0.0009765625), data, vbuf, flags, out]


njCnkEasyPolygonClip.calls = 60
njCnkEasyTextureClip.calls = 60
