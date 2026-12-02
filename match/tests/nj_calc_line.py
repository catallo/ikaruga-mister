"""tests for match/src/nj_calc_line.c (tools/difftest.py; match/GUIDE.md says how they are written). The line buffer
(nj_vtx_write) is in the arena: the store-queue blocks the routines write are compared like any other store.

njCalcLine2D takes its colour from fr4 (the float argument: the bits are stored as the block's word 7). Each segment
reads two ends (16 bytes) and steps size bytes on, so n segments need (n - 1) * size + 16 bytes of points.

njCalcLine3DNearClip reads eight floats (two ends' x, y, z, w) and the screen (_nj_screen_); the two cases of the
near test (the first end in front of the plane, or not) are taken by turns. Its game routine has fmac: the
difference from our fmul and fadd is the rounding of the product, which the harness checks (see difftest.py)."""
import struct

from nj_cnk_tex3d import _scene

NJ_VTX_WRITE, NJ_LINE_R = 0x8C11EF34, 0x8C11EFB8
SCREEN = 0x8C11EB08      # _nj_screen_: xad yad cx cy ooxad ooyad (NJS_SCREEN)
COUNTS = {}


def _k(name):
    c = COUNTS.get(name, 0)
    COUNTS[name] = c + 1
    return c


def njCalcLine2D(t):
    n = t.rng.randrange(1, 5)
    size = t.rng.choice((8, 16))
    nf = ((n - 1) * size + 16) // 4
    t.poke32(NJ_VTX_WRITE, t.buf(0x400))
    t.pokef(NJ_LINE_R, t.rng.uniform(0.5, 2.0))
    return [t.floats(nf), t.f(-10.0, 10.0), n, size]


def njCalcLine3DNearClip(t):
    r = t.rng
    t.poke32(NJ_VTX_WRITE, t.buf(0x400))
    t.pokef(NJ_LINE_R, r.uniform(0.5, 2.0))
    t.pokef(SCREEN, r.uniform(100.0, 400.0))              # xad
    t.pokef(SCREEN + 4, r.uniform(100.0, 400.0))          # yad
    t.pokef(SCREEN + 8, 320.0)                            # cx
    t.pokef(SCREEN + 12, 240.0)                           # cy
    t.pokef(SCREEN + 16, r.uniform(0.2, 1.0))             # ooxad
    t.pokef(SCREEN + 20, r.uniform(0.2, 1.0))             # ooyad
    if r.random() < 0.5:                                  # the first end in front of the plane, the second behind
        z0, z1 = r.uniform(1.1, 5.0), r.uniform(-3.0, 0.9)
    else:
        z0, z1 = r.uniform(-3.0, 0.9), r.uniform(1.1, 5.0)
    v = [r.uniform(-400.0, 400.0), r.uniform(-400.0, 400.0), z0, r.uniform(0.5, 2.0),
         r.uniform(-400.0, 400.0), r.uniform(-400.0, 400.0), z1, r.uniform(0.5, 2.0)]
    return [t.values(v)]



def _screen(t):
    """the screen (_nj_screen_) and the line's width, as the NearClip test sets them"""
    r = t.rng
    t.pokef(NJ_LINE_R, r.uniform(0.5, 2.0))
    t.pokef(SCREEN, r.uniform(100.0, 400.0))              # xad
    t.pokef(SCREEN + 4, r.uniform(100.0, 400.0))          # yad
    t.pokef(SCREEN + 8, 320.0)                            # cx
    t.pokef(SCREEN + 12, 240.0)                           # cy
    t.pokef(SCREEN + 16, r.uniform(0.2, 1.0))             # ooxad
    t.pokef(SCREEN + 20, r.uniform(0.2, 1.0))             # ooyad


def njCalcPoint3DLine(t):
    """the XMTRX, the screen and the clip as nj_cnk_tex3d's scene sets them (W is 1 there, so the sign of zn decides
    the count); 1 to 6 points with z of either sign, so both halves of the game's loop and both sides of the count run."""
    _scene(t)
    count = t.rng.randrange(1, 7)
    pts = []
    for _ in range(count):
        pts += [t.rng.uniform(-20, 20), t.rng.uniform(-20, 20), t.rng.uniform(-20, 20)]
    t.poke32(NJ_VTX_WRITE, t.buf(0x400))
    t.ret = 'r0'
    return [t.values(pts), t.buf(0x400), count]


def njCalcLine3D(t):
    """n segments (1 to 4) of a strip of points, each segment's two points eight floats, the strip's stride size (16:
    one point on; 32 and 48 too). The width and the screen are set. z is junk: the routine does not read it."""
    _screen(t)
    n = t.rng.randrange(1, 5)
    size = t.rng.choice((16, 16, 32, 48))
    nf = ((n - 1) * size + 32) // 4
    t.poke32(NJ_VTX_WRITE, t.buf(0x400))
    vals = [t.rng.uniform(-300.0, 300.0) if i % 4 != 3 else t.rng.uniform(0.5, 2.0) for i in range(nf)]
    return [t.values(vals), n, size]


def njCalcLine3DClip(t):
    """one segment by the case: the first point behind the near plane (z below 1) and the second too (nothing), the
    second in front (cut), both in front (made whole), or the first in front and the second not (cut); the case of the
    call (k mod 4) so that each branch runs over the 25 calls. The w of each point is a positive number."""
    _screen(t)
    r = t.rng
    j = _k('njCalcLine3DClip') % 25
    k = j % 4
    z0 = r.uniform(-3.0, 0.9) if k in (0, 1) else r.uniform(1.1, 5.0)
    z1 = r.uniform(-3.0, 0.9) if k in (0, 3) else r.uniform(1.1, 5.0)
    if j >= 20:                       # the last five calls put one end exactly on the plane (z = 1): the tests are strict
        if j % 2 == 0:
            z0 = 1.0
        else:
            z1 = 1.0
    v = [r.uniform(-300.0, 300.0), r.uniform(-300.0, 300.0), z0, r.uniform(0.5, 2.0),
         r.uniform(-300.0, 300.0), r.uniform(-300.0, 300.0), z1, r.uniform(0.5, 2.0)]
    t.poke32(NJ_VTX_WRITE, t.buf(0x400))
    return [t.values(v)]
