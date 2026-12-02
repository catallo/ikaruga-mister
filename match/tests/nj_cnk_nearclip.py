"""tests for match/src/nj_cnk_nearclip.c (tools/difftest.py; match/GUIDE.md says how they are written).

The triangle's three screen entries (x, y, 1/zn, the fourth word) have 1/zn in front of the clip (strictly between 0 and 1,
the clip's distance being 1.0), at 1.0, over 1, or behind the viewer (below 0); one at least is strictly in front (the
Clip routines call the cut only then). The case (k mod 160) is which of the three are in front (1, 2 or 3 of them, each
place), where they are (inside the 640 by 480 screen, past one edge, all past one edge so that the triangle is dropped,
the behind-the-viewer ones to either side), the vertex type (0x23 or not), the Ninja flag bit 16 (the call is dropped) and
the flat-model flag (never set in the game: UNREACHED below). The blocks go to a 32-byte aligned buffer in the arena."""
import struct

DRAW = 0x8C11EB84
SCREEN, FLAGS, VTYPE, FLAT = 0x8C11EB08, 0x8C11EB6C, 0x8C11F004, 0x8C0DA478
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


def _scene(t, k, flat_ok=False):
    r = t.rng
    t.poke32(DRAW, r.getrandbits(16))
    xad, yad = r.uniform(100, 900), r.uniform(100, 900)
    for i, f in enumerate((xad, yad, r.uniform(100, 900), r.uniform(100, 400), 1.0 / xad, 1.0 / yad)):
        t.pokef(SCREEN + 4 * i, f)
    t.poke32(VTYPE, 0x23 if k % 2 else r.choice((0x29, 0x2A, r.getrandbits(8))))
    t.poke32(FLAGS, (r.getrandbits(32) & ~0x10000) | (0x10000 if k % 31 == 7 else 0))
    t.poke32(FLAT, 1 if flat_ok and k % 9 == 4 else 0)
    t.ret = 'r0'


def _triangle(t, k):
    r = t.rng
    places = [(1, 0, 0), (0, 1, 0), (0, 0, 1), (1, 1, 0), (1, 0, 1), (0, 1, 1), (1, 1, 1)][(k // 2) % 7]
    behind = (r.uniform(1.05, 3.0), 1.0, r.uniform(-1, -0.01), r.uniform(-1, -0.01), -0.5)
    zs = [r.uniform(0.05, 0.95) if p else behind[(k // 3 + 2 * i + r.randrange(2)) % 5] for i, p in enumerate(places)]
    where = r.choice((0, 1, 1, 1, 1, 2, 3, 4, 5))
    if where == 0:
        pos = [(r.uniform(0, 640), r.uniform(0, 480)) for _ in range(3)]
    elif where == 1:                  # one past a different edge each
        pos = [(r.uniform(-300, 900), r.uniform(-300, 800)) for _ in range(3)]
    else:                             # all past one edge: dropped (or not, when behind: the sides differ)
        side = where - 2
        sx, sy = [(-1, 0), (1, 0), (0, -1), (0, 1)][side]
        pos = [((-r.uniform(1, 300)) if sx < 0 else (640 + r.uniform(1, 300)) if sx > 0 else r.uniform(0, 640),
                (-r.uniform(1, 300)) if sy < 0 else (480 + r.uniform(1, 300)) if sy > 0 else r.uniform(0, 480))
               for _ in range(3)]
    if k % 5 == 3 or k % 7 == 2:      # behind the viewer, left and right of the middle, above and below it
        pos = [((0.0, r.uniform(-50, 0), r.uniform(1, 700))[(k + i) % 3 if r.random() < 0.6 else r.randrange(3)],
                (0.0, r.uniform(-50, 0), r.uniform(1, 500))[(k // 2 + i) % 3 if r.random() < 0.6 else r.randrange(3)])
               for i in range(3)]
    ents = []
    for z, (x, y) in zip(zs, pos):
        w = _f(r.uniform(0, 1)) if r.random() < 0.7 else r.getrandbits(32)
        if r.random() < 0.3:
            w = r.getrandbits(32) & 0xFF3F3F3F | 0x00400000
        ents.append(_f(x))
        ents += [_f(y), _f(z), w]
    return [t.words(ents[4 * i:4 * i + 4]) for i in range(3)]


def njCnkEasyPolygonNearClip(t):
    k = _k("p", 160)
    _scene(t, k, True)
    return _triangle(t, k) + [_align(t, 32 * 5)]


def njCnkEasyTextureNearClip(t):
    k = _k("t", 160)
    _scene(t, k, True)
    uv = [t.f(-100.0, 1000.0) for _ in range(6)]
    return uv + _triangle(t, k) + [_align(t, 32 * 5)]


njCnkEasyPolygonNearClip.calls = 160
njCnkEasyTextureNearClip.calls = 160

_ADJ = ('the unsigned-integer-to-float and float-to-unsigned adjustments of the colour bytes (adding 2^32 when the float of a '
        'byte is negative, subtracting it when the interpolated value is past 2^31): the bytes are extu.b results, 0 to 255, '
        'and the interpolated ones lie between two of them, so neither can apply')
UNREACHED = {
    'njCnkEasyPolygonNearClip': _ADJ,
    'njCnkEasyTextureNearClip': _ADJ,
}
