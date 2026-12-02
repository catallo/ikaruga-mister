"""tests for match/src/nj_cnk_simple_teenvdb.c (tools/difftest.py; match/GUIDE.md says how they are written). The screen-vertex
buffer has 8 entries of 8 words (zn, x, y, 1/zn, intensity, specular, the rotated normal's x and y: floats in -1 to 1); x
and y are small integers, so the cross products are of both signs; the strips (1 to 3, 3 to 7 vertices, either sign of the
count, indexes 0 to 7) have a u and v of any 16 bits after each index and each of the user-word counts 0 to 3 after the
third vertex; nj_flags has bit 31 and bit 17 (the uv scroll) random, and the scroll's u and v are random. The blocks go to a
32-byte aligned buffer in the arena."""
import struct

NJ_FLAGS, DRAW, CALC = 0x8C11EB6C, 0x8C11EB84, 0x8C11EB80
SCROLL_U, SCROLL_V = 0x8C0DA498, 0x8C0DA49C
COUNTS = {}


def _align(t, n):
    a = t.buf(n + 32)
    return a + (-a) % 32


def _fb(f):
    return struct.unpack('<I', struct.pack('<f', f))[0]


def _vbuf(t):
    r = t.rng
    words = []
    for _ in range(8):
        words += [r.getrandbits(32), _fb(r.randrange(0, 5)), _fb(r.randrange(0, 5)), _fb(r.uniform(0, 1)),
                  _fb(r.uniform(-1, 1)), _fb(r.uniform(0, 1)), _fb(r.uniform(-1, 1)), _fb(r.uniform(-1, 1))]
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
            out += [r.randrange(-32768, 32768), r.randrange(-32768, 32768)]
            if k >= 2:
                out += [r.randrange(-32768, 32768) for _ in range(skip)]
    data = t.bytes(struct.pack('<%dh' % len(out), *out))
    return data, ns | skip << 14 | (r.getrandbits(16) << 16 if r.random() < 0.3 else 0)


def _common(t, scroll=None):
    r = t.rng
    t.poke32(DRAW, r.getrandbits(16))
    t.poke32(CALC, r.getrandbits(16))
    fl = r.getrandbits(32) & ~0x20000
    if scroll:
        fl |= 0x20000
    t.poke32(NJ_FLAGS, fl)
    t.pokef(SCROLL_U, r.uniform(-1, 1))
    t.pokef(SCROLL_V, r.uniform(-1, 1))
    t.ret = 'r0'
    base = _vbuf(t)
    data, flags = _strips(t)
    return [t.f(-0.5, 0.5), data, base, flags, _align(t, 32 * 40)]


def njCnkSimpleTextureEnvDb(t):
    c = COUNTS.get('e', 0)
    COUNTS['e'] = c + 1
    return _common(t, c % 2)


def njCnkSimpleTextureEnvDbNoScroll(t):
    return _common(t, False)
