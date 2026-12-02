"""tests for match/src/nj_cnk_simple_td8e_near.c (tools/difftest.py; match/GUIDE.md says how they are written). The
triangle's three entries (zn, x, y, 1/zn, two colour words, the normal's x and minus y) have zn over 1.0 (kept) for one to
three of them (every place), the others at 1.0, below it or negative; the Clip routines call the cut only when some zn is
over 1.0. The sign is 1.0 or -1.0 (the determinant's sign then goes both ways), nj_flags bit 16 (the call is dropped) is
set now and then and bit 17 (the uv scroll) on half. The blocks go to a 32-byte aligned buffer in the arena."""
import struct

NJ_FLAGS, DRAW = 0x8C11EB6C, 0x8C11EB84
SCREEN = 0x8C11EB08
UV_U, UV_V = 0x8C0DA498, 0x8C0DA49C
COUNTS = {}


def _k(name, n):
    c = COUNTS.get(name, 0)
    COUNTS[name] = c + 1
    return c % n


def _align(t, n):
    a = t.buf(n + 32)
    return a + (-a) % 32


def _fb(f):
    return struct.unpack('<I', struct.pack('<f', f))[0]


def _scene(t, k):
    r = t.rng
    t.poke32(DRAW, r.getrandbits(16))
    xad, yad = r.uniform(100, 900), r.uniform(100, 900)
    for i, f in enumerate((xad, yad, r.uniform(100, 900), r.uniform(100, 400), 1.0 / xad, 1.0 / yad)):
        t.pokef(SCREEN + 4 * i, f)
    fl = r.getrandbits(32) & ~0x30000
    if k % 31 == 7:
        fl |= 0x10000
    if k % 2:
        fl |= 0x20000
    t.poke32(NJ_FLAGS, fl)
    t.pokef(UV_U, r.uniform(-2, 2))
    t.pokef(UV_V, r.uniform(-2, 2))
    t.ret = 'r0'


def _triangle(t, k):
    r = t.rng
    places = [(1, 0, 0), (0, 1, 0), (0, 0, 1), (1, 1, 0), (1, 0, 1), (0, 1, 1), (1, 1, 1)][(k // 2) % 7]
    behind = (1.0, r.uniform(0.05, 0.95), r.uniform(-3, -0.01), r.uniform(0.05, 0.95), r.uniform(-3, -0.01))
    ents = []
    for i, p in enumerate(places):
        z = r.uniform(1.05, 20) if p else behind[(k // 3 + 2 * i + r.randrange(2)) % 5]
        col = [r.getrandbits(32) if r.random() < 0.7 else r.getrandbits(32) & 0xFF3F3F3F | 0x00400000 for _ in range(2)]
        words = [_fb(z), _fb(r.uniform(-100, 740)), _fb(r.uniform(-100, 580)), _fb(1.0 / z if z else 0.0), col[0], col[1],
                 _fb(r.uniform(-1, 1)), _fb(r.uniform(-1, 1))]
        ents.append(t.words(words))
    return ents


def njCnkSimpleTextureD8EnvNearClip(t):
    k = _k('n', 160)
    _scene(t, k)
    return [t.f(-1.0, 1.0) if k % 4 < 2 else t.f(1.0, 1.0) if k % 4 == 2 else t.f(-1.0, -1.0)] + _triangle(t, k) + [_align(t, 32 * 5)]


def njCnkSimpleTextureD8EnvDbNearClip(t):
    k = _k('d', 160)
    _scene(t, k)
    return _triangle(t, k) + [_align(t, 32 * 5)]


njCnkSimpleTextureD8EnvNearClip.calls = 160
njCnkSimpleTextureD8EnvDbNearClip.calls = 160

_ADJ = ('the unsigned-integer-to-float and float-to-unsigned adjustments of the colour bytes (adding 2^32 when the float of a '
        'byte is negative, subtracting it when the interpolated value is past 2^31): the bytes are extu.b results, 0 to 255, '
        'and the interpolated ones lie between two of them, so neither can apply')
UNREACHED = {
    'njCnkSimpleTextureD8EnvNearClip': _ADJ,
    'njCnkSimpleTextureD8EnvDbNearClip': _ADJ,
}
