"""tests for match/src/nj_cnk_tex3d.c (tools/difftest.py; match/GUIDE.md says how they are written).

The vertices go through the XMTRX (nj_matrix's wrapper, set here to a scale and a translation so that the view-space z of
each vertex is chosen), with the screen (_nj_screen_) and the clip (_nj_clip_) set. The case of the call (k mod 25):
0-4 all vertices in front of the near clip; 5-9 one vertex not past it (njDrawTexture3DEx then clips); 10-14 the last
vertex beyond the far clip; 15-19 the first one; 20-24 a random mix. The vertex words are random: u, v floats and the
colour any bits. njDrawTexture3DEx is deep: the store-queue blocks are in the arena (the Start routines' buffers), the clip
routines it calls are the game's own (in both runs)."""
import struct

import sh4
from nj_matrix import _state as _xf_state
from nj_cnk_clip import CLIP, SCREEN

NJ_PARAM, NJ_BUF, NJ_END, NJ_VTX_WRITE = 0x8C11ECC8, 0x8C11ECCC, 0x8C11EF38, 0x8C11EF34
NJ_FLAGS, VBUF = 0x8C11EB6C, 0x8C11EB78
COUNTS = {}


def _k(name):
    c = COUNTS.get(name, 0)
    COUNTS[name] = c + 1
    return c % 25


def _scene(t, exact=False):
    """the XMTRX (a scale s, a translation), the clip, the screen; returns the view-space maker for vertices"""
    r = t.rng
    s = r.choice((1.0, 1.0, 2.0, 0.5))
    tr = [r.uniform(-5, 5) for _ in range(3)]
    if exact:                           # whole numbers: a vertex can be exactly on the far or the near clip
        s, tr = 1.0, [float(r.randrange(-5, 6)) for _ in range(3)]
    xf = [0.0] * 16
    xf[0] = xf[5] = xf[10] = s
    xf[15] = 1.0
    xf[12], xf[13], xf[14] = tr
    _xf_state['on'] = True
    _xf_state['xf'] = [sh4.f2b(v) for v in xf]
    far, near = r.uniform(80.0, 200.0), r.uniform(0.2, 3.0)
    if exact:
        far, near = 100.0, 2.0
    for i, f in enumerate((far, near, 1.0, -1.0, 1.0, -1.0)):
        t.pokef(CLIP + 4 * i, f)
    scr = (r.uniform(100, 600), -r.uniform(100, 600), r.uniform(100, 600), r.uniform(100, 400))
    for i, f in enumerate(scr):
        t.pokef(SCREEN + 4 * i, f)
    return s, tr, far, near, scr


def _vertices(t, n, scene, case, exact=False):
    s, tr, far, near, scr = scene
    r = t.rng
    out = []
    for i in range(n):
        kind = ('front', 'near', 'far', 'front', 'mix')[case // 5]
        if kind == 'near' and i == (n // 2):
            zn = r.uniform(-4.0, near)
        elif kind == 'far' and case // 5 == 2 and i == n - 1:
            zn = far + r.uniform(0.5, 50)
        elif case // 5 == 3 and i == 0:
            zn = far + r.uniform(0.5, 50)
        elif kind == 'mix' and exact:
            zn = far if i == 0 else near if i == n - 1 else r.choice((near, far, far - 5.0, near + 3.0))
        elif kind == 'mix':
            zn = r.choice((r.uniform(-4.0, near), r.uniform(near + 0.1, far - 0.1), r.uniform(far + 0.1, far + 9)))
        else:
            zn = r.uniform(near + 0.3, far - 0.5)
        x, y = r.uniform(-20, 20), r.uniform(-20, 20)
        out.append(struct.pack('<fffffI', (x - tr[0]) / s, (y - tr[1]) / s, (-zn - tr[2]) / s,
                               r.uniform(0, 1), r.uniform(0, 1), r.getrandbits(32)))
    return b''.join(out)


def njCalcPointT3DP(t):
    k = _k('njCalcPointT3DP')
    t.ret = 'r0'
    exact = k >= 20 and k % 2 == 0
    scene = _scene(t, exact)
    n = t.rng.randrange(1, 6)
    src = t.bytes(_vertices(t, n, scene, k, exact))
    dst = t.buf(24 * n)
    xad, yad, cx, cy = scene[4]
    return [t.f(xad, xad), t.f(yad, yad), t.f(cx, cx), t.f(cy, cy), src, n, dst]


def njDrawTexture3DEx(t):
    k = _k('njDrawTexture3DEx')
    r = t.rng
    exact = k >= 20 and k % 2 == 0
    scene = _scene(t, exact)
    n = r.randrange(3, 7) if 5 <= k < 10 or k >= 20 else r.randrange(1, 7)
    t.poke32(NJ_PARAM, t.words([r.getrandbits(32) for _ in range(8)]))
    t.poke32(NJ_BUF, t.words([t.buf(0x40 + 0x40 * 8), 0, t.buf(0x40 + 0x40 * 8), 0]))
    t.poke32(NJ_END, t.words([0, 0]))
    t.poke32(NJ_FLAGS, r.getrandbits(32))
    t.poke32(VBUF, t.buf(24 * 8 * 2))
    return [t.bytes(_vertices(t, n, scene, k, exact)), n, r.choice((0, 1, r.getrandbits(32)))]
