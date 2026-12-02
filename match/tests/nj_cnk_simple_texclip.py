"""tests for match/src/nj_cnk_simple_texclip.c (tools/difftest.py; match/GUIDE.md says how they are written). The screen-vertex
buffer has 8 entries of 8 words (zn, x, y, 1/zn, intensity, specular, two more): zn is below 1, exactly 1, or over 1 (so
triangles are near, partly near, or clear), x and y small integers (the cross products of both signs and 0), the intensity
random; the strips (1 to 3, 3 to 7 vertices, either sign of the count, indexes 0 to 7) have a u and v of any 16 bits after
each index, and each of the user-word counts 0 to 3 after the third vertex; nj_flags bit 31 is set on some calls. The
NearClip routines are the game's own in both runs, so the screen and the clip are set too. The blocks go to a 32-byte aligned
buffer in the arena.

DbClip's strips leave out one input: a vertex from the third place on (the third vertex of a triangle) whose zn is exactly
1.0. The game's near clip (njCnkSimpleTextureDbNearClip) reads stack words it never wrote when it is given such a vertex as its
third, and the result there depends on the stack's depth, which our C cannot reproduce (match/GUIDE.md: uninitialised stack).
zn 1.0 at the first and second places, and any other zn at the third, are still generated."""
import struct

from common import ARENA

NJ_FLAGS, DRAW, CALC = 0x8C11EB6C, 0x8C11EB84, 0x8C11EB80
CLIP, SCREEN = 0x8C11EB38, 0x8C11EB08


def _align(t, n):
    a = t.buf(n + 32)
    return a + (-a) % 32


def _fb(f):
    return struct.unpack('<I', struct.pack('<f', f))[0]


def _env(t):
    r = t.rng
    for i, f in enumerate((r.uniform(80, 300), r.uniform(0.5, 2.0))):
        t.pokef(CLIP + 4 * i, f)
    xad, yad = r.uniform(100, 600), r.uniform(100, 600)
    for i, f in enumerate((xad, yad, r.uniform(100, 600), r.uniform(100, 400), 1.0 / xad, 1.0 / yad)):
        t.pokef(SCREEN + 4 * i, f)


def _vbuf(t):
    r = t.rng
    words = []
    for _ in range(8):
        zn = r.choice((0.5, 1.0, 1.0, 2.0, 3.0, 5.0, 2.5, 0.2, 7.0))
        words += [_fb(zn), _fb(r.randrange(0, 5)), _fb(r.randrange(0, 5)), _fb(r.uniform(0, 1)),
                  r.choice((_fb(r.uniform(-1, 1)), r.getrandbits(32))), _fb(r.uniform(0, 1)), r.getrandbits(32),
                  r.getrandbits(32)]
    return t.words(words)


def _strips_safe(t, base):
    """_strips, without a third-or-later vertex whose entry has zn exactly 1.0 (see the module's text)"""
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
            out += [r.randrange(-32768, 32768), r.randrange(-32768, 32768)]
            if k >= 2:
                out += [r.randrange(-32768, 32768) for _ in range(skip)]
    data = t.bytes(struct.pack('<%dh' % len(out), *out))
    return data, ns | skip << 14 | (r.getrandbits(16) << 16 if r.random() < 0.3 else 0)


def _strips(t):
    r = t.rng
    skip = r.randrange(4)
    ns = r.randrange(1, 4)
    out = []
    for _ in range(ns):
        n = r.randrange(3, 8)
        out.append(n if r.random() < 0.5 else -n)
        for k in range(n):
            out.append(r.randrange(0, 8))
            out += [r.randrange(-32768, 32768), r.randrange(-32768, 32768)]
            if k >= 2:
                out += [r.randrange(-32768, 32768) for _ in range(skip)]
    data = t.bytes(struct.pack('<%dh' % len(out), *out))
    return data, ns | skip << 14 | (r.getrandbits(16) << 16 if r.random() < 0.3 else 0)


def _scale(t):
    return t.f(0.00390625, 0.00390625) if t.rng.random() < 0.5 else t.f(0.0009765625, 0.0009765625)


def _common(t, lit, safe=False):
    r = t.rng
    t.poke32(DRAW, r.getrandbits(16))
    t.poke32(CALC, r.getrandbits(16))
    t.poke32(NJ_FLAGS, r.getrandbits(32))
    _env(t)
    t.ret = 'r0'
    base = _vbuf(t)
    data, flags = _strips_safe(t, base) if safe else _strips(t)
    f = [t.f(-0.5, 0.5)] if lit else []
    return f + [_scale(t), data, base, flags, _align(t, 32 * 400)]


def njCnkSimpleTextureClip(t):
    return _common(t, True)


def njCnkSimpleTextureD8Clip(t):
    return _common(t, False)


def njCnkSimpleTextureD8DbClip(t):
    return _common(t, False)


def njCnkSimpleTextureDbClip(t):
    return _common(t, True, safe=True)


for _f in (njCnkSimpleTextureClip, njCnkSimpleTextureD8Clip, njCnkSimpleTextureD8DbClip, njCnkSimpleTextureDbClip):
    _f.calls = 60
