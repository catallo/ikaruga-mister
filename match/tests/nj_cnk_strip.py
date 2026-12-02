"""tests for match/src/nj_cnk_strip.c (tools/difftest.py; match/GUIDE.md says how they are written). The screen-vertex
buffer has 8 entries of 4 words (floats, the fourth a float 0 to 1 or any bits); the strips (1 to 3, 3 to 6 vertices, either
sign of the count, indexes from -2 to 5) have each of the user-word counts 0 to 3 after the third vertex; the textured
ones a u and v of any 16 bits after each index. The blocks go to a 32-byte aligned buffer in the arena (the store queue is
not RAM to the interpreter), words 4 and 5 of the polygon blocks as they were."""
import struct

COUNTS = {}
DRAW, CALC = 0x8C11EB84, 0x8C11EB80


def _align(t, n):
    a = t.buf(n + 32)
    return a + (-a) % 32


def _vbuf(t):
    r = t.rng
    words = []
    for _ in range(8):
        words += [struct.unpack('<I', struct.pack('<f', r.uniform(-500, 500)))[0] for _ in range(3)]
        words.append(r.choice((struct.unpack('<I', struct.pack('<f', r.uniform(0, 1)))[0], r.getrandbits(32))))
    pad = t.words([r.getrandbits(32) for _ in range(8)])
    base = t.words(words)
    return base


def _strips(t, textured):
    r = t.rng
    skip = r.randrange(4)
    ns = r.randrange(1, 4)
    out = []
    for _ in range(ns):
        n = r.randrange(3, 7)
        out.append(n if r.random() < 0.5 else -n)
        for k in range(n):
            out.append(r.randrange(-2, 6))
            if textured:
                out += [r.randrange(-32768, 32768), r.randrange(-32768, 32768)]
            if k >= 2:
                out += [r.randrange(-32768, 32768) for _ in range(skip)]
    data = t.bytes(struct.pack('<%dh' % len(out), *out))
    return data, ns | skip << 14 | (r.getrandbits(16) << 16 if r.random() < 0.3 else 0)


def _common(t, textured):
    r = t.rng
    t.poke32(DRAW, r.getrandbits(16))
    t.poke32(CALC, r.getrandbits(16))
    t.ret = 'r0'
    pad = t.words([0] * 16)            # entries have room before them for the negative indexes
    base = _vbuf(t)
    data, flags = _strips(t, textured)
    return data, base, flags, _align(t, 32 * 24)


def njCnkEasyPolygon(t):
    data, base, flags, out = _common(t, False)
    return [data, base, flags, out]


def njCnkEasyTexture(t):
    data, base, flags, out = _common(t, True)
    return [t.f(0.00390625, 0.00390625) if t.rng.random() < 0.5 else t.f(0.0009765625, 0.0009765625), data, base,
            flags, out]
