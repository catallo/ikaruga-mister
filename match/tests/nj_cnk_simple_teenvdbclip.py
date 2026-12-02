"""tests for match/src/nj_cnk_simple_teenvdbclip.c (tools/difftest.py; match/GUIDE.md says how they are written). As
nj_cnk_simple_teenv.py, with the entries' zn (word 0) one of 0.5, 1.0 (exactly: the two near tests differ there), 1.5, 3
(mostly in front of 1.0, so the triangles are drawn, culled, and cut by the near clip), and the near clip's
screen and clip planes set."""
import struct

from nj_cnk_simple_teenv import _align, _fb, NJ_FLAGS, DRAW, CALC, SCROLL_U, SCROLL_V

COUNTS = {}
CLIP, SCREEN = 0x8C11EB38, 0x8C11EB08


def _vbuf(t, zig, reach=False):
    r = t.rng
    words = []
    bad = r.randrange(8)
    for i in range(8):
        zn = r.choice((0.5, 1.0, 1.5, 2.0, 3.0, 3.0, 3.0, 3.0, 3.0, 3.0, 3.0, 5.0))
        x, y = r.randrange(0, 5), r.randrange(0, 5)
        if zig:                          # a strip of regular triangles, all facing the same way, one vertex perhaps behind
            x, y = i // 2 * 2, i % 2 * 2
            zn = r.choice((0.5, 1.0)) if i == bad and r.random() < 0.7 else 3.0
        if reach:                        # entry 3 behind the near plane: the third triangle of the strip is cut after a run
            zn = 0.5 if i == 3 else 3.0
        words += [_fb(zn), _fb(x), _fb(y), _fb(1.0 / zn), _fb(r.uniform(-1, 1)),
                  _fb(r.uniform(0, 1)), _fb(r.uniform(-1, 1)), _fb(r.uniform(-1, 1))]
    return t.words(words)


def _strips(t, zig, reach=False):
    r = t.rng
    skip = r.randrange(4)
    ns = r.randrange(2, 7)
    out = []
    for _ in range(ns):
        n = r.randrange(3, 9) if zig else r.randrange(3, 13)
        if reach:                        # one strip of 4 to 8 entries, facing the front: the cut comes with a run open
            n = r.randrange(4, 9)
            out.append(n)
        else:
            out.append(n if r.random() < 0.5 else -n)
        for k in range(n):
            out.append(k % 8 if zig else r.randrange(0, 8))
            out += [r.randrange(-32768, 32768), r.randrange(-32768, 32768)]
            if k >= 2:
                out += [r.randrange(-32768, 32768) for _ in range(skip)]
    data = t.bytes(struct.pack('<%dh' % len(out), *out))
    return data, ns | skip << 14 | (r.getrandbits(16) << 16 if r.random() < 0.3 else 0)


def _common(t, scroll, reach=False):
    r = t.rng
    t.poke32(DRAW, r.getrandbits(16))
    t.poke32(CALC, r.getrandbits(16))
    fl = r.getrandbits(32) & ~0x20000
    if reach:
        fl &= ~0x80000000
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
    zig = reach or r.random() < 0.6
    base = _vbuf(t, zig, reach)
    data, flags = _strips(t, zig, reach)
    return [t.f(-0.5, 0.5), data, base, flags, _align(t, 32 * 300)]


def njCnkSimpleTextureEnvDbClip(t):
    c = COUNTS.get('e', 0)
    COUNTS['e'] = c + 1
    return _common(t, c % 2, reach=c % 4 == 1)


def njCnkSimpleTextureEnvDbClipNoScroll(t):
    return _common(t, False)
