"""tests for match/src/nj_cnk_simple_pnc.c (tools/difftest.py; match/GUIDE.md says how they are written).

The triangle's three screen entries (8 words: zn, x, y, 1/zn, intensity, specular, junk) have zn in front of the clip
(over 1.0), at 1.0, below it, or negative (behind the viewer; 1/zn is then negative); one at least is in front (the Clip
routines call the cut only then). The case (k mod 160) is which of the three are in front, where they are (inside the
640 by 480 screen, past one edge, all past one edge so that the triangle is dropped, the behind-the-viewer ones on either
side), the Ninja flag bit 16 (the call is dropped) and the winding sign (either way, so the facing test goes both ways).
The blocks go to a 32-byte aligned buffer in the arena."""
import struct

DRAW = 0x8C11EB84
SCREEN, FLAGS = 0x8C11EB08, 0x8C11EB6C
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


def _triangle(t, k):
    r = t.rng
    places = [(1, 0, 0), (0, 1, 0), (0, 0, 1), (1, 1, 0), (1, 0, 1), (0, 1, 1), (1, 1, 1)][(k // 2) % 7]
    behind = (1.0, r.uniform(0.05, 0.95), r.uniform(-8, -1.05), r.uniform(-1, -0.01), -0.5)
    zs = [r.uniform(1.05, 6.0) if p else behind[(k // 3 + 2 * i + r.randrange(2)) % 5] for i, p in enumerate(places)]
    where = r.choice((0, 1, 1, 1, 1, 2, 3, 4, 5))
    if where == 0:
        pos = [(r.uniform(0, 640), r.uniform(0, 480)) for _ in range(3)]
    elif where == 1:
        pos = [(r.uniform(-300, 900), r.uniform(-300, 800)) for _ in range(3)]
    else:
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
        ooz = 1.0 / z
        ents += [_f(z), _f(x), _f(y), _f(ooz), _f(r.uniform(-1, 1)), _f(r.uniform(0, 1)), r.getrandbits(32),
                 r.getrandbits(32)]
    return [t.words(ents[8 * i:8 * i + 8]) for i in range(3)]


def njCnkSimplePolygonNearClip(t):
    k = _k('p', 160)
    r = t.rng
    t.poke32(DRAW, r.getrandbits(16))
    xad, yad = r.uniform(100, 900), r.uniform(100, 900)
    for i, f in enumerate((xad, yad, r.uniform(100, 900), r.uniform(100, 400), 1.0 / xad, 1.0 / yad)):
        t.pokef(SCREEN + 4 * i, f)
    t.poke32(FLAGS, (r.getrandbits(32) & ~0x10000) | (0x10000 if k % 31 == 7 else 0))
    t.ret = 'r0'
    sign = t.f(1.0, 1.0) if k % 3 else t.f(-1.0, -1.0)
    return [t.f(-0.5, 0.5), sign] + _triangle(t, k) + [_align(t, 32 * 5)]


njCnkSimplePolygonNearClip.calls = 160
