"""tests for match/src/nj_light.c (tools/difftest.py; match/GUIDE.md says how they are written).

The single lights and the multi-light sets' setters are stores (and the flags' bits), run deep. The Matrices routines call
the game's njCalcPoint and njCalcVector (deep too): they read the XMTRX, which nj_matrix's wrapper sets for a test
(its _xmtrx). njCalcScreen reads _nj_screen_ and _nj_clip_, which the test sets for each of its branches.

The game's callers number the multi-light sets' lights from 1 (0 is all six for the switch). Light 0 is tested too: the
routines' arithmetic gives the same as the game's for it (the shift that the SH-4 makes of a negative count is written as a
test on the count).
"""
import struct

from nj_matrix import _xmtrx

MAT_A, MAT_B = 0x8C130A00, 0x8C130B20      # the Easy and the Simple multi-light sets (nj_system.c: nj_mat_a, nj_mat_b)
SCREEN, CLIP = 0x8C11EB08, 0x8C11EB38      # _nj_screen_ and _nj_clip_
COUNTS = {}


def _k(name, n=25):
    """the number of this call of the routine's test, modulo n: each call takes the next case"""
    c = COUNTS.get(name, 0)
    COUNTS[name] = c + 1
    return c % n


def _set(t, base, k):
    """a multi-light set at base for call k: lights 0 to e (e = k mod 7) with the last marked; light i on unless
    (i + k) mod 3 is 0, a point when (i + k) mod 2 is 0; the flag words above the last light junk. The six inputs, the
    ambient and the colours are floats in a sane range; the rest of the set is junk, the same in both runs."""
    r = t.rng
    e = k % 7
    flags = 0
    for i in range(e + 1):
        on = (i + k) % 3 != 0
        pt = (i + k) % 2 == 0
        flags |= (on << (3 * i)) | (pt << (3 * i + 1))
    flags |= 4 << (3 * e)
    flags |= r.getrandbits(32) & ~((1 << (3 * e + 3)) - 1) & 0xFFFFFFFF
    for w in range(0x120 // 4):
        t.poke32(base + 4 * w, r.getrandbits(32))
    for i in range(6):
        for j in range(3):
            t.pokef(base + 12 * i + 4 * j, r.uniform(-2.0, 2.0))
    t.poke32(base + 0x50, flags)
    for j in range(3):
        t.pokef(base + 0x54 + 4 * j, r.uniform(0.0, 1.0))
    for i in range(6):
        for j in range(3):
            t.pokef(base + 0x74 + 0x20 * i + 4 * j, r.uniform(0.0, 1.0))


# ---- the single lights (deep: they only store) ----

def njCnkSetEasyLight(t):
    return [t.f(), t.f(), t.f()]


def njCnkSetEasyLightIntensity(t):
    return [t.f(0.0, 2.0), t.f(0.0, 1.0)]


def njCnkSetEasyLightColor(t):
    return [t.f(0.0, 1.0), t.f(0.0, 1.0), t.f(0.0, 1.0)]


def njCnkSetSimpleLight(t):
    return [t.f(), t.f(), t.f()]


def njCnkSetSimpleLightIntensity(t):
    return [t.f(0.0, 2.0), t.f(0.0, 1.0)]


def njCnkSetSimpleLightColor(t):
    return [t.f(0.0, 1.0), t.f(0.0, 1.0), t.f(0.0, 1.0)]


# ---- the Easy multi-light set (nj_mat_a) ----

def njCnkSetEasyMultiLight(t):
    _set(t, MAT_A, _k('njCnkSetEasyMultiLight'))
    return [t.rng.randrange(0, 7)]


def njCnkSetEasyMultiLightSwitch(t):
    k = _k('njCnkSetEasyMultiLightSwitch')
    _set(t, MAT_A, k)
    return [t.rng.randrange(0, 7), (0, 1, 0x80000000, 0)[k % 4]]


def njCnkSetEasyMultiAmbient(t):
    _set(t, MAT_A, _k('njCnkSetEasyMultiAmbient'))
    return [t.f(0.0, 1.0), t.f(0.0, 1.0), t.f(0.0, 1.0)]


def njCnkSetEasyMultiLightColor(t):
    _set(t, MAT_A, _k('njCnkSetEasyMultiLightColor'))
    return [t.rng.randrange(0, 7), t.f(0.0, 1.0), t.f(0.0, 1.0), t.f(0.0, 1.0)]


def njCnkSetEasyMultiLightVectorEx(t):
    _set(t, MAT_A, _k('njCnkSetEasyMultiLightVectorEx'))
    return [t.rng.randrange(0, 7), t.f(), t.f(), t.f()]


def njCnkSetEasyMultiLightMatrices(t):
    _set(t, MAT_A, _k('njCnkSetEasyMultiLightMatrices'))
    _xmtrx(t)
    return []


# ---- the Simple multi-light set (nj_mat_b) ----

def njCnkSetSimpleMultiLight(t):
    _set(t, MAT_B, _k('njCnkSetSimpleMultiLight'))
    return [t.rng.randrange(0, 7)]


def njCnkSetSimpleMultiLightSwitch(t):
    k = _k('njCnkSetSimpleMultiLightSwitch')
    _set(t, MAT_B, k)
    return [t.rng.randrange(0, 7), (0, 1, 0x80000000, 0)[k % 4]]


def njCnkSetSimpleMultiAmbient(t):
    _set(t, MAT_B, _k('njCnkSetSimpleMultiAmbient'))
    return [t.f(0.0, 1.0), t.f(0.0, 1.0), t.f(0.0, 1.0)]


def njCnkSetSimpleMultiLightColor(t):
    _set(t, MAT_B, _k('njCnkSetSimpleMultiLightColor'))
    return [t.rng.randrange(0, 7), t.f(0.0, 1.0), t.f(0.0, 1.0), t.f(0.0, 1.0)]


def njCnkSetSimpleMultiLightVectorEx(t):
    _set(t, MAT_B, _k('njCnkSetSimpleMultiLightVectorEx'))
    return [t.rng.randrange(0, 7), t.f(), t.f(), t.f()]


def njCnkSetSimpleMultiLightMatrices(t):
    _set(t, MAT_B, _k('njCnkSetSimpleMultiLightMatrices'))
    _xmtrx(t)
    return []


# ---- njCalcScreen ----

def _f32(v):
    """v rounded to a single-precision float, as the SH-4 keeps it"""
    return struct.unpack('<f', struct.pack('<f', v))[0]


def njCalcScreen(t):
    """a point in front of the screen (-z between 50 and 900), the screen's scale and centre, and the clip. The case
    of the call (k mod 7) is: inside; beyond the far clip; nearer than the near clip; screen x left of d[0].x; right of
    d[0].y; screen y below d[1].x; above d[1].y. The bounds are set around the point's screen position (computed in
    single precision, as the routine does) for the inside case, and one bound moved past it for each failing case.
    On calls 7 to 13 every inside bound is set exactly on the point's value, so that the comparisons' strictness shows."""
    k = _k('njCalcScreen')
    r = t.rng
    case = k % 7
    edge = 7 <= k < 14
    xad, yad = _f32(r.uniform(200.0, 600.0)), _f32(-r.uniform(200.0, 600.0))
    cx, cy = _f32(r.uniform(100.0, 500.0)), _f32(r.uniform(100.0, 400.0))
    x, y = _f32(r.uniform(-300.0, 300.0)), _f32(r.uniform(-300.0, 300.0))
    z = _f32(-r.uniform(50.0, 900.0))
    zn = -z
    inv = _f32(1.0 / zn)
    sx = _f32(_f32(_f32(x * inv) * xad) + cx)
    sy = _f32(_f32(_f32(y * inv) * yad) + cy)
    fclip, nclip = _f32(zn + 500.0), _f32(zn - 500.0)
    d0x, d0y = _f32(sx - 5.0), _f32(sx + 5.0)
    d1x, d1y = _f32(sy - 5.0), _f32(sy + 5.0)
    if edge:
        fclip, nclip, d0x, d0y, d1x, d1y = zn, zn, sx, sx, sy, sy
    if case == 1:
        fclip = _f32(zn - 1.0)
    elif case == 2:
        nclip = _f32(zn + 1.0)
    elif case == 3:
        d0x = _f32(sx + 1.0)
    elif case == 4:
        d0y = _f32(sx - 1.0)
    elif case == 5:
        d1x = _f32(sy + 1.0)
    elif case == 6:
        d1y = _f32(sy - 1.0)
    t.pokef(SCREEN + 0x00, xad)
    t.pokef(SCREEN + 0x04, yad)
    t.pokef(SCREEN + 0x08, cx)
    t.pokef(SCREEN + 0x0C, cy)
    t.pokef(CLIP + 0x00, fclip)
    t.pokef(CLIP + 0x04, nclip)
    t.pokef(CLIP + 0x18, d0x)
    t.pokef(CLIP + 0x1C, d0y)
    t.pokef(CLIP + 0x20, d1x)
    t.pokef(CLIP + 0x24, d1y)
    t.ret = 'r0'
    return [t.values([x, y, z]), t.buf(4), t.buf(4)]
