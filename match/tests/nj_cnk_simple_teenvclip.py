"""tests for match/src/nj_cnk_simple_teenvclip.c (tools/difftest.py; match/GUIDE.md says how they are written). As
nj_cnk_simple_teenv.py, with the entries' zn (word 0) one of 0.5, 1.0 (exactly: the two near tests differ there), 1.5, 3
(mostly in front of 1.0, so the triangles are drawn, culled, and cut by the near clip), and the near clip's
screen and clip planes set."""
import struct

from nj_cnk_simple_teenv import _align, _fb, _strips, NJ_FLAGS, DRAW, CALC, SCROLL_U, SCROLL_V

COUNTS = {}
CLIP, SCREEN = 0x8C11EB38, 0x8C11EB08


def _vbuf(t):
    r = t.rng
    words = []
    for _ in range(8):
        zn = r.choice((0.5, 1.0, 1.5, 2.0, 3.0, 3.0, 3.0, 5.0))
        words += [_fb(zn), _fb(r.randrange(0, 5)), _fb(r.randrange(0, 5)), _fb(1.0 / zn), _fb(r.uniform(-1, 1)),
                  _fb(r.uniform(0, 1)), _fb(r.uniform(-1, 1)), _fb(r.uniform(-1, 1))]
    return t.words(words)


def _common(t, scroll):
    r = t.rng
    t.poke32(DRAW, r.getrandbits(16))
    t.poke32(CALC, r.getrandbits(16))
    fl = r.getrandbits(32) & ~0x20000
    if scroll:
        fl |= 0x20000
    t.poke32(NJ_FLAGS, fl)
    t.pokef(SCROLL_U, r.uniform(-1, 1))
    t.pokef(SCROLL_V, r.uniform(-1, 1))
    for i, f in enumerate((r.uniform(80, 300), 1.0)):
        t.pokef(CLIP + 4 * i, f)
    xad, yad = r.uniform(100, 600), r.uniform(100, 600)
    for i, f in enumerate((xad, yad, r.uniform(100, 600), r.uniform(100, 400), 1.0 / xad, 1.0 / yad)):
        t.pokef(SCREEN + 4 * i, f)
    t.ret = 'r0'
    base = _vbuf(t)
    data, flags = _strips(t)
    return [t.f(-0.5, 0.5), data, base, flags, _align(t, 32 * 80)]


def njCnkSimpleTextureEnvClip(t):
    c = COUNTS.get('e', 0)
    COUNTS['e'] = c + 1
    return _common(t, c % 2)


def njCnkSimpleTextureEnvClipNoScroll(t):
    return _common(t, False)
