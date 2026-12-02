"""tests for match/src/nj_cnk_easy_bump.c (tools/difftest.py; match/GUIDE.md says how they are written).

The strips and the screen-vertex buffer are those of nj_cnk_strip.py (njCnkEasyTextureBump: the strips' indexes -2 to 5, any
zn) and of nj_cnk_easyclip.py (the Clip: indexes 0 to 7, zn in front, exactly 1.0, behind, and NaN, the screen and the
near-clip constants set). The bump words (nj_cnk_bump_f, the light, the XMTRX from nj_matrix) are random; the colour word
(_nj_cnk_easy_bump_lt_color_) is any bits. The near clip, njCnkEasyTextureBumpNearClip, is the game's own and runs inside.

Clip: a third vertex (the strip's vertex from the third place on, which the near clip gets as its third argument) whose zn is
exactly 1.0 or NaN is left out, as nj_cnk_simple_pdb.py does: the game's near clip reads stack words it never writes when given
such a vertex as its third, and the result there depends on the stack's depth, which our C cannot reproduce (match/GUIDE.md:
uninitialised stack). zn 1.0 or NaN at the first and second places, and any other zn at the third, are still generated."""
import struct

from nj_matrix import _xmtrx
from nj_cnk_strip import _align, _vbuf, _strips

DRAW, CALC = 0x8C11EB84, 0x8C11EB80
CLIP, SCREEN, FLAGS, VTYPE, FLAT = 0x8C11EB38, 0x8C11EB08, 0x8C11EB6C, 0x8C11F004, 0x8C0DA478
LIGHT, BUMP_F, LT = 0x8C11EFBC, 0x8C11F008, 0x8C0DA490
COUNTS = {}
NAN = float('nan')


def _k(name, n):
    c = COUNTS.get(name, 0)
    COUNTS[name] = c + 1
    return c % n


def _f(x):
    return struct.unpack('<I', struct.pack('<f', x))[0]


def _bump(t):
    """the bump's six words, the light (direction, intensity, ambient), the colour word and the XMTRX: random"""
    r = t.rng
    for i in range(6):
        t.pokef(BUMP_F + 4 * i, r.uniform(-1, 1))
    for i, f in enumerate((r.uniform(-1, 1), r.uniform(-1, 1), r.uniform(-1, 1), -r.uniform(0.1, 2.0),
                           r.uniform(0.0, 0.5))):
        t.pokef(LIGHT + 4 * i, f)
    t.poke32(LT, r.getrandbits(32))
    _xmtrx(t)


def _common(t):
    r = t.rng
    t.poke32(DRAW, r.getrandbits(16))
    t.poke32(CALC, r.getrandbits(16))
    _bump(t)
    t.ret = 'r0'


def njCnkEasyTextureBump(t):
    _common(t)
    base = _vbuf(t)
    data, flags = _strips(t, True)
    scale = t.f(0.00390625, 0.00390625) if t.rng.random() < 0.5 else t.f(0.0009765625, 0.0009765625)
    return [scale, data, base, flags, _align(t, 32 * 24)]


def _vbuf_clip(t):
    """8 screen entries (x, y, 1/zn, a fourth word): zn in front (0 to 1), 1.0, 0, over 1, below 0, and NaN (the entries
    whose zn is 1.0 or NaN are left out of the strips' third and later places, see the top of this file)"""
    r = t.rng
    zns = []
    words = []
    for _ in range(8):
        zn = r.choice((r.uniform(0.05, 0.95), r.uniform(0.05, 0.95), r.uniform(0.05, 0.95), 1.0, 0.0,
                       r.uniform(1.05, 3), r.uniform(-1, -0.01), NAN))
        zns.append(zn)
        words += [_f(r.uniform(0, 640)), _f(r.uniform(0, 480)), _f(zn) if zn == zn else 0x7FC00000,
                  r.getrandbits(32)]
    base = t.words(words)
    return base, zns


def _bad(z):
    return z == 1.0 or z != z


def _strips_clip(t, zns):
    r = t.rng
    good = [i for i in range(8) if not _bad(zns[i])]
    skip = r.randrange(4)
    ns = r.randrange(1, 4)
    out = []
    for _ in range(ns):
        n = r.randrange(3, 7)
        out.append(n if r.random() < 0.5 else -n)
        for k in range(n):
            idx = r.randrange(0, 8)
            if k >= 2 and _bad(zns[idx]):
                idx = r.choice(good)
            out.append(idx)
            out += [r.randrange(-32768, 32768), r.randrange(-32768, 32768)]
            if k >= 2:
                out += [r.randrange(-32768, 32768) for _ in range(skip)]
    data = t.bytes(struct.pack('<%dh' % len(out), *out))
    return data, ns | skip << 14 | (r.getrandbits(16) << 16 if r.random() < 0.3 else 0)


def njCnkEasyTextureBumpClip(t):
    r = t.rng
    k = _k('c', 25)
    _common(t)
    xad, yad = r.uniform(100, 900), r.uniform(100, 900)
    for i, f in enumerate((xad, yad, r.uniform(100, 900), r.uniform(100, 400), 1.0 / xad, 1.0 / yad)):
        t.pokef(SCREEN + 4 * i, f)
    for i, f in enumerate((r.uniform(80, 300), r.uniform(0.5, 2.0))):
        t.pokef(CLIP + 4 * i, f)
    t.poke32(VTYPE, 0x23 if k % 2 else r.choice((0x29, 0x2A, r.getrandbits(8))))
    t.poke32(FLAGS, r.getrandbits(32) & ~0x10000)
    t.poke32(FLAT, 0)
    base, zns = _vbuf_clip(t)
    data, flags = _strips_clip(t, zns)
    scale = t.f(0.00390625, 0.00390625) if k % 2 else t.f(0.0009765625, 0.0009765625)
    return [scale, data, base, flags, _align(t, 32 * 160)]


njCnkEasyTextureBumpClip.calls = 25
