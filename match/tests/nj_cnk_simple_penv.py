"""tests for match/src/nj_cnk_simple_penv.c (tools/difftest.py; match/GUIDE.md says how they are written). The ...NoScroll routines are Sega's underscore-prefixed ones (named without it, which difftest skips). The screen-vertex
buffer has 8 entries of 8 words (zn, x, y, 1/zn, intensity or colour, specular, the normal's x and y): zn is over 1 (in
front), under 1, exactly 1 or not a number; x and y are small integers, so the cross products are of both signs; the strips
(1 to 3 of 3 to 7 vertices, either sign, indexes 0 to 7, user words 0 to 3 after the third vertex) are random. nj_flags has
bit 17 (the uv scroll) and bit 31 (the winding) set at random, the scroll's offsets and the ambient are random. The game's
own Texture...NearClip routines run in both runs (the clip and the screen are set for them). The blocks go to a 32-byte
aligned buffer in the arena.

The DbClip routines (the scroll one and its NoScroll) leave out one input: a vertex from the third place on (the third vertex
of a triangle) whose zn is exactly 1.0 or not a number. The game's near clip reads stack words it never wrote when it is given
such a vertex as its third, and the result there depends on the stack's depth, which our C cannot reproduce (match/GUIDE.md:
uninitialised stack). zn 1.0 or NaN at the first and second places, and any other zn at the third, are still generated."""
import struct

NJ_FLAGS, DRAW, CALC = 0x8C11EB6C, 0x8C11EB84, 0x8C11EB80
CLIP, SCREEN = 0x8C11EB38, 0x8C11EB08
SCROLL_U, SCROLL_V = 0x8C0DA498, 0x8C0DA49C
COUNTS = {}


def _k(name, n):
    c = COUNTS.get(name, 0)
    COUNTS[name] = c + 1
    return c % n


def _align(t, n):
    a = t.buf(n + 32)
    return a + (-a) % 32


def _fb(f):
    return struct.unpack('<I', struct.pack('<f', f))[0]


def _zn(r, mode):
    if mode == 0:
        return r.uniform(1.1, 6)
    return r.choice((r.uniform(1.1, 6), r.uniform(1.1, 6), r.uniform(0.05, 0.95), r.uniform(-1, 0.95), 1.0, 1.0,
                     float('nan')))


def _common(t, name, lit, clip, safe=False):
    r = t.rng
    k = _k(name, 60)
    mode = k % 3 != 0
    neg = clip and k % 4 == 3            # every intensity behind the ambient: the clamp to the ambient in the cut's blocks
    t.poke32(DRAW, r.getrandbits(16))
    t.poke32(CALC, r.getrandbits(16))
    fl = r.getrandbits(32) & ~0x80020000
    if k % 2:
        fl |= 0x20000
    if (k // 2) % 2:
        fl |= 0x80000000
    t.poke32(NJ_FLAGS, fl)
    t.pokef(SCROLL_U, r.uniform(-2, 2))
    t.pokef(SCROLL_V, r.uniform(-2, 2))
    if clip:
        for i, f in enumerate((r.uniform(80, 300), r.uniform(0.5, 2.0))):
            t.pokef(CLIP + 4 * i, f)
        xad, yad = r.uniform(100, 600), r.uniform(100, 600)
        for i, f in enumerate((xad, yad, r.uniform(100, 600), r.uniform(100, 400), 1.0 / xad, 1.0 / yad)):
            t.pokef(SCREEN + 4 * i, f)
    t.ret = 'r0'
    words, zns = [], []
    for k in range(8):
        zn = _zn(r, mode if clip else 0)
        if safe and k == 7 and all(z == 1.0 or z != z for z in zns + [zn]):
            zn = 2.0                      # an entry the strips can take as a third vertex
        zns.append(zn)
        words += [_fb(zn), _fb(r.randrange(0, 5)), _fb(r.randrange(0, 5)), _fb(r.uniform(0, 1)),
                  _fb(r.uniform(-1, -0.05) if neg else r.uniform(-1, 1)) if lit else r.getrandbits(32), _fb(r.uniform(0, 1)) if lit else r.getrandbits(32),
                  _fb(r.uniform(-1, 1)), _fb(r.uniform(-1, 1))]
    vbuf = t.words(words)
    skip = r.randrange(4)
    ns = r.randrange(1, 4)
    out = []
    for _ in range(ns):
        n = r.randrange(3, 8)
        out.append(n if r.random() < 0.5 else -n)
        for j in range(n):
            idx = r.randrange(0, 8)
            if safe and j >= 2 and (zns[idx] == 1.0 or zns[idx] != zns[idx]):
                idx = r.choice([i for i in range(8) if zns[i] == zns[i] and zns[i] != 1.0])
            out.append(idx)
            if j >= 2:
                out += [r.randrange(-32768, 32768) for _ in range(skip)]
    data = t.bytes(struct.pack('<%dh' % len(out), *out))
    args = [data, vbuf, ns | skip << 14 | (r.getrandbits(16) << 16 if r.random() < 0.3 else 0), _align(t, 32 * 90)]
    if lit:
        args.insert(0, t.f(-0.5, 0.5))
    return args


def _mk(name, lit, clip):
    def f(t):
        return _common(t, name, lit, clip, name in ('njCnkSimplePolygonEnvDbClip', 'njCnkSimplePolygonEnvDbClipNoScroll'))
    f.__name__ = name
    f.calls = 60 if clip else 40
    return f


for _name, _lit, _clip in (
        ('njCnkSimplePolygonD8Env', False, False), ('njCnkSimplePolygonD8EnvClip', False, True),
        ('njCnkSimplePolygonD8EnvDbClip', False, True),
        ('njCnkSimplePolygonEnv', True, False), ('njCnkSimplePolygonEnvNoScroll', True, False),
        ('njCnkSimplePolygonEnvClip', True, True), ('njCnkSimplePolygonEnvClipNoScroll', True, True),
        ('njCnkSimplePolygonEnvDb', True, False), ('njCnkSimplePolygonEnvDbNoScroll', True, False),
        ('njCnkSimplePolygonEnvDbClip', True, True), ('njCnkSimplePolygonEnvDbClipNoScroll', True, True)):
    globals()[_name] = _mk(_name, _lit, _clip)


njCnkSimplePolygonEnvDbClip.calls = 200     # the path past the zn tests is rare: 6 of 200 calls reach its last instruction
