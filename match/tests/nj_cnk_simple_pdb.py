"""tests for match/src/nj_cnk_simple_pdb.c (tools/difftest.py; match/GUIDE.md says how they are written). The screen vertices
and strips are those of nj_cnk_simple_pd8.py (x and y small integers a third of the calls, so the cross products are
sometimes 0; zn mostly over 1.0 for the Clip one, with some under, equal to 1.0 and negative), the intensity and the ambient
random (so the clamp goes both ways), nj_flags bit 31 on some calls. The near clip runs inside (deep); the blocks go to a
32-byte aligned buffer in the arena.

DbClip's strips leave out one input: a vertex from the third place on (the third vertex of a triangle) whose zn is
exactly 1.0. The game's near clip (njCnkSimplePolygonDbNearClip) reads stack words it never wrote when it is given such
a vertex as its third, and the result there depends on the stack's depth, which our C cannot reproduce (match/GUIDE.md:
uninitialised stack). zn 1.0 at the first and second places, and any other zn at the third, are still generated."""
import struct

from common import ARENA
from nj_cnk_simple_pd8 import _align, _vbuf, _strips, COUNTS

NJ_FLAGS, DRAW, CALC, SCREEN = 0x8C11EB6C, 0x8C11EB84, 0x8C11EB80, 0x8C11EB08


def _strips_clip(t, base):
    """_strips (nj_cnk_simple_pd8.py), without a third-or-later vertex whose entry has zn exactly 1.0 (see the module's text)"""
    r = t.rng
    zn = [struct.unpack_from('<f', t.mem, base - ARENA + 32 * k)[0] for k in range(8)]
    skip = r.randrange(4)
    ns = r.randrange(1, 4)
    out = []
    for _ in range(ns):
        n = r.randrange(3, 8)
        out.append(n if r.random() < 0.5 else -n)
        for k in range(n):
            idx = r.randrange(0, 8)
            if k >= 2 and zn[idx] == 1.0:
                idx = r.choice([i for i in range(8) if zn[i] != 1.0])
            out.append(idx)
            if k >= 2:
                out += [r.randrange(-32768, 32768) for _ in range(skip)]
    data = t.bytes(struct.pack('<%dh' % len(out), *out))
    return data, ns | skip << 14 | (r.getrandbits(16) << 16 if r.random() < 0.3 else 0)


def _common(t, name, mode_of, clip=False):
    r = t.rng
    c = COUNTS.get(name, 0)
    COUNTS[name] = c + 1
    t.poke32(DRAW, r.getrandbits(16))
    t.poke32(CALC, r.getrandbits(16))
    t.poke32(NJ_FLAGS, r.getrandbits(32) & ~0x10000)
    xad, yad = r.uniform(100, 900), r.uniform(100, 900)
    for i, f in enumerate((xad, yad, r.uniform(100, 900), r.uniform(100, 400), 1.0 / xad, 1.0 / yad)):
        t.pokef(SCREEN + 4 * i, f)
    t.ret = 'r0'
    base = _vbuf(t, mode_of(c), c % 3 == 0)
    data, flags = _strips_clip(t, base) if clip else _strips(t)
    return [t.f(-0.5, 0.5), data, base, flags, _align(t, 32 * 160)]


def njCnkSimplePolygonDb(t):
    return _common(t, 'db', lambda c: 0)


def njCnkSimplePolygonDbClip(t):
    return _common(t, 'dbc', lambda c: c % 5 != 0, clip=True)


njCnkSimplePolygonDbClip.calls = 80     # the path past the near clip's third-vertex test is rare: 2 of 80 calls reach it
