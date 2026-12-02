"""tests for match/src/nj_cnk_simple_pd8.c (tools/difftest.py; match/GUIDE.md says how they are written). The screen vertices and
strips: zn (word 0) mostly over 1.0 (some under, equal, negative), x and y small integers half the time (so the cross products
are sometimes 0), word 4 any bits (the colour); strips of 3 to 7 vertices, either sign of the count, indexes 0 to 7, skip words
after the third vertex. The near clip runs inside (deep). The blocks go to a 32-byte aligned buffer in the arena."""
import struct

NJ_FLAGS, DRAW, CALC, SCREEN = 0x8C11EB6C, 0x8C11EB84, 0x8C11EB80, 0x8C11EB08
COUNTS = {}


def _align(t, n):
    a = t.buf(n + 32)
    return a + (-a) % 32


def _fb(f):
    return struct.unpack('<I', struct.pack('<f', f))[0]


def _vbuf(t, mode, ints=False):
    r = t.rng
    words = []
    for _ in range(8):
        if mode == 0:
            zn = r.uniform(1.05, 5)
        else:
            zn = r.choice((r.uniform(1.05, 5), r.uniform(1.05, 5), r.uniform(0.1, 0.95), 1.0, -r.uniform(0.1, 3)))
        words += [_fb(zn), _fb(float(r.randrange(0, 5)) if ints else r.uniform(-100, 740)),
                  _fb(float(r.randrange(0, 5)) if ints else r.uniform(-100, 580)), _fb(1.0 / zn),
                  _fb(r.uniform(-1, 1)), _fb(r.uniform(0, 1)), r.getrandbits(32), r.getrandbits(32)]
    return t.words(words)


def _strips(t):
    r = t.rng
    skip = r.randrange(4)
    ns = r.randrange(1, 4)
    out = []
    for _ in range(ns):
        n = r.randrange(3, 8)
        out.append(n if r.random() < 0.5 else -n)
        for k in range(n):
            out.append(r.randrange(0, 8))
            if k >= 2:
                out += [r.randrange(-32768, 32768) for _ in range(skip)]
    data = t.bytes(struct.pack('<%dh' % len(out), *out))
    return data, ns | skip << 14 | (r.getrandbits(16) << 16 if r.random() < 0.3 else 0)


def _common(t, name, mode_of):
    r = t.rng
    c = COUNTS.get(name, 0)
    COUNTS[name] = c + 1
    t.poke32(DRAW, r.getrandbits(16))
    t.poke32(CALC, r.getrandbits(16))
    t.poke32(NJ_FLAGS, r.getrandbits(32) & ~0x10000)
    xad, yad = r.uniform(100, 900), r.uniform(100, 900)
    for i, f in enumerate((xad, yad, r.uniform(100, 900), r.uniform(100, 400), 1.0 / xad, 1.0 / yad)):
        t.pokef(SCREEN + 4 * i, f)
    t.ret = 'r0'
    base = _vbuf(t, mode_of(c), c % 3 == 0)
    data, flags = _strips(t)
    return [data, base, flags, _align(t, 32 * 160)]


def njCnkSimplePolygonD8Clip(t):
    return _common(t, 'd8c', lambda c: c % 5 != 0)
