"""tests for match/src/nj_cnk_simple_poly.c (tools/difftest.py; match/GUIDE.md says how they are written). The strips are
those of nj_cnk_simple_strip.py: 1 to 3 strips of 3 to 7 vertices, either sign of the count, indexes 0 to 7, skip words
after the third vertex. The screen entries have zn on both sides of 1.0 for the clipped routines (mostly over it, some
under, equal, negative), x and y small integers half the time (so the cross products are sometimes 0), and words 4 to 7
any bits (the colour, the normal). The game's own near clips run inside (deep); their screen and clip values are set.
The blocks go to a 32-byte aligned buffer in the arena (the store queue is not RAM to the interpreter). nj_flags has
bit 31 (the winding) and bit 17 (the uv scroll) set at random; the scroll's offsets are random."""
import struct

NJ_FLAGS, DRAW, CALC = 0x8C11EB6C, 0x8C11EB84, 0x8C11EB80
SCREEN, CLIP = 0x8C11EB08, 0x8C11EB38
SCROLL_U, SCROLL_V = 0x8C0DA498, 0x8C0DA49C
COUNTS = {}


def _k(name):
    c = COUNTS.get(name, 0)
    COUNTS[name] = c + 1
    return c


def _align(t, n):
    a = t.buf(n + 32)
    return a + (-a) % 32


def _fb(f):
    return struct.unpack('<I', struct.pack('<f', f))[0]


def _screen(t, r):
    xad, yad = r.uniform(100, 900), r.uniform(100, 900)
    for i, f in enumerate((xad, yad, r.uniform(100, 900), r.uniform(100, 400), 1.0 / xad, 1.0 / yad)):
        t.pokef(SCREEN + 4 * i, f)


def _vbuf(t, mixed, ints=False, anybits=False):
    """8 screen entries: zn over 1.0 (all of them when not mixed), or some on both sides, 1.0, negative"""
    r = t.rng
    words = []
    for _ in range(8):
        if anybits:
            words += [r.getrandbits(32), _fb(r.randrange(0, 5)), _fb(r.randrange(0, 5)), _fb(r.uniform(0, 1)),
                      _fb(r.uniform(-1, 1)), _fb(r.uniform(0, 1)), r.getrandbits(32), r.getrandbits(32)]
            continue
        if not mixed:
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


def _counts(t):
    r = t.rng
    t.poke32(DRAW, r.getrandbits(16))
    t.poke32(CALC, r.getrandbits(16))


def njCnkSimplePolygon(t):
    r = t.rng
    _counts(t)
    t.poke32(NJ_FLAGS, r.getrandbits(32))
    t.ret = 'r0'
    base = _vbuf(t, False, anybits=True)
    data, flags = _strips(t)
    return [t.f(-0.5, 0.5), data, base, flags, _align(t, 32 * 40)]


def njCnkSimplePolygonClip(t):
    r = t.rng
    c = _k('clip')
    _counts(t)
    t.poke32(NJ_FLAGS, r.getrandbits(32) & ~0x10000)
    _screen(t, r)
    t.ret = 'r0'
    base = _vbuf(t, c % 5 != 0)
    data, flags = _strips(t)
    return [t.f(-0.5, 0.5), data, base, flags, _align(t, 32 * 160)]


def njCnkSimplePolygonD8(t):
    r = t.rng
    c = _k('d8')
    _counts(t)
    t.poke32(NJ_FLAGS, r.getrandbits(32) & ~0x10000)
    _screen(t, r)
    t.ret = 'r0'
    base = _vbuf(t, False, c % 3 == 0)
    data, flags = _strips(t)
    return [data, base, flags, _align(t, 32 * 160)]


def njCnkSimplePolygonD8Db(t):
    r = t.rng
    c = _k('d8db')
    _counts(t)
    t.poke32(NJ_FLAGS, r.getrandbits(32) & ~0x10000)
    _screen(t, r)
    t.ret = 'r0'
    base = _vbuf(t, False, c % 3 == 0)
    data, flags = _strips(t)
    return [data, base, flags, _align(t, 32 * 160)]


def njCnkSimplePolygonD8DbClip(t):
    r = t.rng
    c = _k('d8dbclip')
    _counts(t)
    t.poke32(NJ_FLAGS, r.getrandbits(32) & ~0x10000)
    for i, f in enumerate((r.uniform(80, 300), r.uniform(0.5, 2.0))):
        t.pokef(CLIP + 4 * i, f)
    _screen(t, r)
    t.ret = 'r0'
    base = _vbuf(t, c % 4 != 0, c % 3 == 0)
    data, flags = _strips(t)
    return [data, base, flags, _align(t, 32 * 160)]


def njCnkSimplePolygonD8EnvDb(t):
    r = t.rng
    _counts(t)
    t.poke32(NJ_FLAGS, r.getrandbits(32))
    t.pokef(SCROLL_U, r.uniform(-2, 2))
    t.pokef(SCROLL_V, r.uniform(-2, 2))
    t.ret = 'r0'
    words = []
    for _ in range(8):
        words += [_fb(r.uniform(1.1, 6)), _fb(r.randrange(0, 5)), _fb(r.randrange(0, 5)), _fb(r.uniform(0, 1)),
                  r.getrandbits(32), r.getrandbits(32), _fb(r.uniform(-1, 1)), _fb(r.uniform(-1, 1))]
    base = t.words(words)
    data, flags = _strips(t)
    return [data, base, flags, _align(t, 32 * 90)]
