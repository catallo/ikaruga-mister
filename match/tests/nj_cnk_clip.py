"""tests for match/src/nj_cnk_clip.c (tools/difftest.py; match/GUIDE.md says how they are written).

njCnkModelClip multiplies the model's centre by the XMTRX (set through nj_matrix's wrapper) and reads _nj_clip_ and
_nj_screen_. The XMTRX here is a scaled rotation-free matrix with a translation, so that the centre's view position is
known and each of the six exits is chosen by the case of the call (k mod 7): inside; beyond the far clip; not past the
near clip; off the left, the right, the top and the bottom of the screen. Calls 7 to 13 put each limit exactly on the
value it is compared with (small integers: exact in single precision), so the comparisons' strictness shows."""
import sh4
from nj_matrix import _state

CLIP, SCREEN = 0x8C11EB38, 0x8C11EB08
COUNTS = {}


def _k(name):
    c = COUNTS.get(name, 0)
    COUNTS[name] = c + 1
    return c % 25


def njCnkModelClip(t):
    k = _k('njCnkModelClip')
    t.ret = 'r0'
    r = t.rng
    case = k % 7
    edge = 7 <= k < 14
    rnd = k >= 14
    # XMTRX: diagonal scale s and a translation (tx, ty, tz); the model's centre is (cx, cy, cz)
    s = 1.0 if not rnd else r.choice((0.5, 1.0, 2.0, -1.0))
    tx, ty, tz = (r.randrange(-3, 4) for _ in range(3)) if not rnd else (r.uniform(-9, 9) for _ in range(3))
    xf = [0.0] * 16
    xf[0] = xf[5] = xf[10] = s
    xf[15] = 1.0
    xf[12], xf[13], xf[14] = tx, ty, tz
    _state['on'] = True
    _state['xf'] = [sh4.f2b(v) for v in xf]
    xad, yad = (2.0, 4.0) if not rnd else (r.uniform(1.0, 5.0), r.uniform(1.0, 5.0))
    rad = float(r.randrange(1, 4)) if not rnd else r.uniform(0.0, 5.0)
    zr_view = 10.0                      # zn + rad, for the inside and the side cases
    zn = zr_view - rad
    cz = (-zn - tz) / s if s != 0 else 0.0
    cx, cy = -tx / s, -ty / s              # the centre at the view's x = y = 0
    far, near = 100.0, 1.0
    x1, x0, y1, y0 = 3.0, -3.0, 5.0, -5.0   # the clip's x and y limits (times zr)
    if rnd:
        cz = r.uniform(-60, 5)
        cx, cy = r.uniform(-300, 300), r.uniform(-300, 300)
        far, near = r.uniform(20, 100), r.uniform(0, 5)
        x1, y1 = r.uniform(0, 3), r.uniform(0, 3)
        x0, y0 = -r.uniform(0, 3), -r.uniform(0, 3)
    else:
        lim = zr_view
        if case in (1, 2):                  # the sphere is inside the screen limits: only the depth clips it
            x1, x0, y1, y0 = 100.0, -100.0, 100.0, -100.0
        sx, sy = xad * s, yad * s           # the screen x of the centre's x is x * xad
        if case == 0:
            pass
        elif case == 1:
            cz = (-(far + rad + (0 if edge else 5)) - tz) / s
        elif case == 2:
            zr_ = near + (0 if edge else -0.5)
            cz = (-(zr_ - rad) - tz) / s
            lim = zr_
        elif case == 3:                     # x - rx > x1 * zr
            cx = ((x1 * lim + xad * rad) / xad + (0 if edge else 8) - tx) / s
        elif case == 4:                     # x0 * zr > x + rx
            cx = ((x0 * lim - xad * rad) / xad - (0 if edge else 8) - tx) / s
        elif case == 5:
            cy = ((y1 * lim - yad * rad) / yad + (0 if edge else 8) - ty) / s
        else:
            cy = ((y0 * lim + yad * rad) / yad - (0 if edge else 8) - ty) / s
        if edge and case in (3, 4, 5, 6):   # the sphere's far side on the limit exactly: not clipped
            pass
    for a, v in ((CLIP, (far, near, x1, x0, y1, y0)), (SCREEN, (xad, yad))):
        for i, f in enumerate(v):
            t.pokef(a + 4 * i, f)
    m = t.buf(0x20)
    for off, f in ((8, cx), (12, cy), (16, cz), (20, rad)):
        t.pokef(m + off, f)
    return [m]
