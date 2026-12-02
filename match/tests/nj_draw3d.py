"""tests for match/src/nj_draw3d.c (tools/difftest.py; match/GUIDE.md says how they are written). The Start routines and
the ends run deep, with the draw state and the store-queue blocks as nj_draw2d's test has them (the blocks are in the
arena). njDrawTexture3DExSetData's vertices go through the XMTRX and the clip, as nj_cnk_tex3d's test sets them up: the
case of the call (k mod 25) picks the path: all in front (written), one at the near clip (njTextureClip3DP), one beyond the
far clip (nothing)."""
from nj_draw2d import _state as _state2d, _vertices as _vertices4
from nj_cnk_tex3d import _scene, _vertices as _vertices6

M = 0xFFFFFFFF
NJ_VTX_WRITE, VBUF = 0x8C11EF34, 0x8C11EB78
COUNTS = {}


def _k(name):
    c = COUNTS.get(name, 0)
    COUNTS[name] = c + 1
    return c % 25


def njDrawPolygon(t):
    _state2d(t)
    count = t.rng.randrange(1, 5)
    return [_vertices4(t, count, 4), count, t.rng.choice((0, 1, t.rng.getrandbits(32)))]


def njDrawPolygon3DExEnd(t):
    _state2d(t)
    return []


def njDrawTexture3DExStart(t):
    _state2d(t)
    return [t.rng.choice((0, 1, 2, t.rng.getrandbits(32)))]


def njDrawTexture3DExEnd(t):
    _state2d(t)
    return []


def njDrawTexture3DExSetData(t):
    k = _k('njDrawTexture3DExSetData')
    exact = k >= 20 and k % 2 == 0
    scene = _scene(t, exact)
    n = t.rng.randrange(1, 6)
    t.poke32(VBUF, t.buf(0x200))
    t.poke32(NJ_VTX_WRITE, t.buf(0x400))
    return [t.bytes(_vertices6(t, n, scene, k, exact)), n]
