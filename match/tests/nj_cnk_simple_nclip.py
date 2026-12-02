"""tests for match/src/nj_cnk_simple_nclip.c (tools/difftest.py; match/GUIDE.md says how they are written).

Each near clip gets a triangle of three 32-byte screen entries (zn, x, y, 1/zn, then the colour word or the intensity, the
specular or the second colour, and the normal's two floats), with at least one vertex in front of the plane (zn over 1.0,
the Clip routines call the cut only then), the others in front, at 1.0, below it or behind the viewer (negative zn), in
the 640 by 480 screen, past one edge, past one edge all round (so the outcode test drops it), or behind the viewer on either
side of the middle. The sign (the winding) is 1.0 or -1.0, so the culls go both ways; nj_flags bit 16 (the call is dropped)
is set on one call in 31 and bit 17 (the uv scroll) on half. The texture coordinates are random floats, the ambient one
(-0.5 to 0.5) so the floor of the intensity goes both ways. The blocks go to a 32-byte aligned buffer in the arena.

The third vertex never has zn exactly 1.0: the game's near clips read stack words they never wrote when it is given such a
vertex as their third, and the result there depends on the stack's depth, which our C cannot reproduce (match/GUIDE.md:
uninitialised stack). Zn 1.0 at the first and second places is still generated. NaN is never generated.

The colour words (the D8 family) are random bits; their interpolation has four adjustments for a negative byte (an unsigned
conversion) that cannot run: the bytes are 0 to 255 and the interpolated ones lie between two of them."""
import struct

NJ_FLAGS, DRAW = 0x8C11EB6C, 0x8C11EB84
SCREEN = 0x8C11EB08                       # xad, yad, cx, cy, ooxad, ooyad
UV_U, UV_V = 0x8C0DA498, 0x8C0DA49C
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


def _zn(r, i, place):
    if place:
        return r.uniform(1.05, 6.0)
    options = [r.uniform(0.05, 0.95), r.uniform(-8, -1.05), r.uniform(-1, -0.01)]
    if i < 2:
        options.append(1.0)
    return r.choice(options)


def _triangle(t, k, colour):
    """the three entries as the strip routines' triangle: colour words (random bits) or floats in word 4 and 5"""
    r = t.rng
    places = [(1, 0, 0), (0, 1, 0), (0, 0, 1), (1, 1, 0), (1, 0, 1), (0, 1, 1), (1, 1, 1)][(k // 2) % 7]
    zs = [_zn(r, i, p) for i, p in enumerate(places)]
    where = r.choice((0, 1, 1, 1, 1, 2, 3, 4, 5))
    if where == 0:
        pos = [(r.uniform(0, 640), r.uniform(0, 480)) for _ in range(3)]
    elif where == 1:
        pos = [(r.uniform(-300, 900), r.uniform(-300, 800)) for _ in range(3)]
    else:
        sx, sy = [(-1, 0), (1, 0), (0, -1), (0, 1)][where - 2]
        pos = [((-r.uniform(1, 300)) if sx < 0 else (640 + r.uniform(1, 300)) if sx > 0 else r.uniform(0, 640),
                (-r.uniform(1, 300)) if sy < 0 else (480 + r.uniform(1, 300)) if sy > 0 else r.uniform(0, 480))
               for _ in range(3)]
    if k % 5 == 3 or k % 7 == 2:      # behind the viewer, left and right of the middle, above and below it
        pos = [((0.0, r.uniform(-50, 0), r.uniform(1, 700))[(k + i) % 3 if r.random() < 0.6 else r.randrange(3)],
                (0.0, r.uniform(-50, 0), r.uniform(1, 500))[(k // 2 + i) % 3 if r.random() < 0.6 else r.randrange(3)])
               for i in range(3)]
    ents = []
    for z, (x, y) in zip(zs, pos):
        if colour:
            w4, w5 = r.getrandbits(32), r.getrandbits(32)
        else:
            w4, w5 = r.uniform(-1, 1), r.uniform(0, 1)
        ents += [_f(z), _f(x), _f(y), _f(1.0 / z), _f(w4) if not colour else w4, _f(w5) if not colour else w5,
                 _f(r.uniform(-1, 1)), _f(r.uniform(-1, 1))]
    return [t.words(ents[8 * i:8 * i + 8]) for i in range(3)]


def _uv(t):
    return [t.f(-2, 2) for _ in range(6)]


def njCnkSimplePolygonD8NearClip(t):
    k = _k('d8', 160)
    _scene(t, k)
    sign = t.f(1.0, 1.0) if k % 3 else t.f(-1.0, -1.0)
    return [sign] + _triangle(t, k, True) + [_align(t, 32 * 5)]


def njCnkSimplePolygonD8DbNearClip(t):
    k = _k('d8d', 160)
    _scene(t, k)
    return _triangle(t, k, True) + [_align(t, 32 * 5)]


def njCnkSimplePolygonDbNearClip(t):
    k = _k('pdb', 160)
    _scene(t, k)
    sign = t.f(1.0, 1.0) if k % 3 else t.f(-1.0, -1.0)
    return [t.f(-0.5, 0.5), sign] + _triangle(t, k, False) + [_align(t, 32 * 5)]


def njCnkSimpleTextureNearClip(t):
    k = _k('tx', 160)
    _scene(t, k)
    sign = t.f(1.0, 1.0) if k % 3 else t.f(-1.0, -1.0)
    return _uv(t) + [t.f(-0.5, 0.5), sign] + _triangle(t, k, False) + [_align(t, 32 * 5)]


def njCnkSimpleTextureD8NearClip(t):
    k = _k('td8', 160)
    _scene(t, k)
    sign = t.f(1.0, 1.0) if k % 3 else t.f(-1.0, -1.0)
    return _uv(t) + [sign] + _triangle(t, k, True) + [_align(t, 32 * 5)]


def njCnkSimpleTextureD8DbNearClip(t):
    k = _k('td8d', 160)
    _scene(t, k)
    return _uv(t) + _triangle(t, k, True) + [_align(t, 32 * 5)]


def njCnkSimpleTextureDbNearClip(t):
    k = _k('tdb', 160)
    _scene(t, k)
    sign = t.f(1.0, 1.0) if k % 3 else t.f(-1.0, -1.0)
    return _uv(t) + [t.f(-0.5, 0.5), sign] + _triangle(t, k, False) + [_align(t, 32 * 5)]


def njCnkSimpleTextureEnvNearClip(t):
    k = _k('env', 160)
    _scene(t, k)
    sign = t.f(1.0, 1.0) if k % 3 else t.f(-1.0, -1.0)
    return [t.f(-0.5, 0.5), sign] + _triangle(t, k, False) + [_align(t, 32 * 5)]


def njCnkSimpleTextureEnvDbNearClip(t):
    k = _k('envd', 160)
    _scene(t, k)
    sign = t.f(1.0, 1.0) if k % 3 else t.f(-1.0, -1.0)
    return [t.f(-0.5, 0.5), sign] + _triangle(t, k, False) + [_align(t, 32 * 5)]


for _f_ in (njCnkSimplePolygonD8NearClip, njCnkSimplePolygonD8DbNearClip, njCnkSimplePolygonDbNearClip,
            njCnkSimpleTextureNearClip, njCnkSimpleTextureD8NearClip, njCnkSimpleTextureD8DbNearClip,
            njCnkSimpleTextureDbNearClip, njCnkSimpleTextureEnvNearClip, njCnkSimpleTextureEnvDbNearClip):
    _f_.calls = 160

_ADJ = ('the unsigned-integer-to-float and float-to-unsigned adjustments of the colour bytes (adding 2^32 when the float of a '
        'byte is negative, subtracting it when the interpolated value is past 2^31): the bytes are extu.b results, 0 to 255, '
        'and the interpolated ones lie between two of them, so neither can apply')
UNREACHED = {
    'njCnkSimplePolygonD8NearClip': _ADJ,
    'njCnkSimplePolygonD8DbNearClip': _ADJ,
    'njCnkSimpleTextureD8NearClip': _ADJ,
    'njCnkSimpleTextureD8DbNearClip': _ADJ,
}
