"""tests for match/src/nj_cnk_mpoly.c (tools/difftest.py; match/GUIDE.md says how they are written).

The screen-vertex buffer has 8 entries of 8 words (zn, x, y, 1 / zn, alpha, r, g, b: floats): zn is in front of the near
clip (over 1.0), exactly 1.0, behind it (0 to 1) or negative; x and y in the 640 by 480 screen or past its edges (for the
dropped triangles). The strips (1 to 3 of 3 to 6 vertices, either sign of the count, indexes 0 to 7, user words 0 to 3 after
the third vertex) are random; the colour floats the callers pass (fr4 to fr10) are random. The NearClip routine is the game's
own in the Clip tests (in both runs); the screen, the flags and the flat-model flag are set. A triangle with its only front
vertex at exactly 1.0 would give the cut no vertex (the game writes the stack's words then), so such vertices (zn = 1.0)
come only with one over 1.0 in the triangle, or in strips all in front. The blocks go to a 32-byte aligned buffer."""
import struct

DRAW, CALC = 0x8C11EB84, 0x8C11EB80
SCREEN, FLAGS, FLAT = 0x8C11EB08, 0x8C11EB6C, 0x8C0DA478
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


def _scene(t, k, flat):
    r = t.rng
    t.poke32(DRAW, r.getrandbits(16))
    t.poke32(CALC, r.getrandbits(16))
    xad, yad = r.uniform(100, 600), r.uniform(100, 600)
    for i, f in enumerate((xad, yad, r.uniform(100, 600), r.uniform(100, 400), 1.0 / xad, 1.0 / yad)):
        t.pokef(SCREEN + 4 * i, f)
    t.poke32(FLAGS, (r.getrandbits(32) & ~0x10000) | (0x10000 if k % 31 == 7 else 0))
    t.poke32(FLAT, 1 if flat and k % 9 == 4 else 0)
    t.ret = 'r0'
    return [t.f(0.2, 1.5) for _ in range(4)] + [t.f(-0.3, 0.6) for _ in range(3)]


def _entry(r, zn, where):
    if where == 0:
        x, y = r.uniform(0, 640), r.uniform(0, 480)
    else:
        x, y = r.uniform(-300, 900), r.uniform(-300, 800)
    ooz = r.choice((r.uniform(0.01, 2.0), r.uniform(-1, -0.01), 0.0))
    return [_f(zn), _f(x), _f(y), _f(ooz)] + [_f(r.uniform(0, 1.5)) for _ in range(4)]


def _front(r):
    return r.uniform(1.05, 40.0)


def _behind(r):
    return r.choice((r.uniform(0.05, 0.95), r.uniform(-5, -0.01)))


def _vbuf(t, k, clip):
    r = t.rng
    ents = []
    mode = k % 4
    for i in range(8):
        if mode == 0:
            zn = _front(r)
        elif mode == 1:
            zn = _front(r) if r.random() < 0.7 else _behind(r)
        else:
            zn = r.choice((_front(r), _behind(r)))
        ents.append(_entry(r, zn, r.choice((0, 0, 1))))
    if clip and k % 7 == 3:                           # all in front, some at 1.0
        for e in ents:
            e[0] = _f(r.choice((1.0, _front(r))))
    return t.words([w for e in ents for w in e])


def _strips(t):
    r = t.rng
    skip = r.randrange(4)
    ns = r.randrange(1, 4)
    out = []
    for _ in range(ns):
        n = r.randrange(3, 7)
        out.append(n if r.random() < 0.5 else -n)
        for j in range(n):
            out.append(r.randrange(0, 8))
            if j >= 2:
                out += [r.randrange(-32768, 32768) for _ in range(skip)]
    return t.bytes(struct.pack('<%dh' % len(out), *out)), ns | skip << 14


def njCnkEasyMultiPolygon(t):
    k = _k('p', 40)
    fl = _scene(t, k, False)
    data, flags = _strips(t)
    return fl + [data, _vbuf(t, k, False), flags | (t.rng.getrandbits(16) << 16 if k % 3 == 0 else 0), _align(t, 32 * 60)]


def njCnkEasyMultiPolygonClip(t):
    k = _k('c', 80)
    fl = _scene(t, k, False)
    data, flags = _strips(t)
    return fl + [data, _vbuf(t, k, True), flags, _align(t, 32 * 60)]


def _triangle(t, k):
    """three entries: which are in front by the case k (1, 2 or 3 of them, each place), a vertex at 1.0 with a front one"""
    r = t.rng
    places = [(1, 0, 0), (0, 1, 0), (0, 0, 1), (1, 1, 0), (1, 0, 1), (0, 1, 1), (1, 1, 1)][k % 7]
    zs = [_front(r) if p else _behind(r) for p in places]
    if k % 11 == 5:
        zs = [r.choice((1.0, z)) if not p else z for z, p in zip(zs, places)]
    where = r.choice((0, 0, 1, 1, 2, 3, 4, 5))
    ents = []
    for z in zs:
        if where < 2:
            e = _entry(r, z, where)
        else:                           # all past one edge: dropped
            side = where - 2
            e = _entry(r, z, 0)
            xs = (-r.uniform(1, 300), 640 + r.uniform(1, 300), r.uniform(0, 640), r.uniform(0, 640))[side]
            ys = (r.uniform(0, 480), r.uniform(0, 480), -r.uniform(1, 300), 480 + r.uniform(1, 300))[side]
            e[1], e[2] = _f(xs), _f(ys)
        ents.append(e)
    if k % 5 == 3 or k % 6 == 2:         # behind the viewer in 1/zn: the outcode's other side
        for e in ents:
            if r.random() < 0.6:
                e[3] = _f(r.choice((-0.5, -0.1, -2.0)))
                e[1] = _f(r.choice((0.0, r.uniform(-50, 0), r.uniform(1, 700))))
                e[2] = _f(r.choice((0.0, r.uniform(-50, 0), r.uniform(1, 500))))
    return [t.words(e) for e in ents]


def njCnkEasyMultiPolygonNearClip(t):
    k = _k('n', 200)
    fl = _scene(t, k, True)
    return fl + _triangle(t, k) + [_align(t, 32 * 5)]


njCnkEasyMultiPolygon.calls = 40
njCnkEasyMultiPolygonClip.calls = 80
njCnkEasyMultiPolygonNearClip.calls = 200

