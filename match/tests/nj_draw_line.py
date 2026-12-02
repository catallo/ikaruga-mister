"""tests for match/src/nj_draw_line.c (tools/difftest.py; match/GUIDE.md says how they are written). The line run's start
and end run deep (the draw state of nj_draw2d's test). The line strips make their vertices in the screen buffer: deep,
through the XMTRX of nj_cnk_tex3d's scene; the case of the call picks the path of njDrawLine3DExSetStrip (the first point
made, or not, or clipped)."""
from nj_draw2d import _state as _state2d
import struct

from nj_cnk_tex3d import _scene

M = 0xFFFFFFFF
VBUF = 0x8C11EB78
NJ_VTX_WRITE, NJ_LINE_R = 0x8C11EF34, 0x8C11EFB8     # the line routines' write pointer and width (njDrawLineExStart)
COUNTS = {}


def _k(name):
    c = COUNTS.get(name, 0)
    COUNTS[name] = c + 1
    return c % 25


def njDrawLineExStart(t):
    _state2d(t)
    return [t.f(-10.0, 10.0), t.u32(0, M), t.rng.choice((0, 1, 2, t.rng.getrandbits(32)))]


def njDrawLineExEnd(t):
    _state2d(t)
    return []


def njDrawLine2DExSetStrip(t):
    count = t.rng.randrange(2, 6)
    t.poke32(VBUF, t.buf(0x400))
    t.poke32(NJ_VTX_WRITE, t.buf(0x400))
    t.pokef(NJ_LINE_R, t.rng.uniform(0.5, 2.0))
    return [t.floats(2 * count), t.f(0.5, 2.0), count]


def njDrawLine3DExSetStrip(t):
    """the points' signs (njCalcPoint3DLine counts the ones it puts on one side): none, all, the first, or mixed, so
    that the strip is made as a whole, not made at all, or made segment by segment and clipped"""
    k = _k('njDrawLine3DExSetStrip')
    _scene(t)
    count = t.rng.randrange(2, 6)
    mode = k % 4
    pts = []
    for i in range(count):
        if mode == 0:
            z = -t.rng.uniform(5.0, 20.0)
        elif mode == 1:
            z = t.rng.uniform(5.0, 20.0)
        elif mode == 2:
            z = t.rng.uniform(5.0, 20.0) if i == 0 else -t.rng.uniform(5.0, 20.0)
        else:
            z = t.rng.choice((-1, 1)) * t.rng.uniform(5.0, 20.0)
        pts.append(struct.pack('<3f', t.rng.uniform(-20, 20), t.rng.uniform(-20, 20), z))
    t.poke32(VBUF, t.buf(0x400))
    t.poke32(NJ_VTX_WRITE, t.buf(0x400))
    t.pokef(NJ_LINE_R, t.rng.uniform(0.5, 2.0))
    return [t.bytes(b''.join(pts)), count]
