"""tests for match/src/nj_cnk_simple_td8e.c (tools/difftest.py; match/GUIDE.md says how they are written). The screen-vertex
buffer has 8 entries of 8 words (zn, x, y, 1/zn, colour word, a float, the normal's x and minus y); x and y are small
integers, so the cross products are of both signs (and sometimes 0); the strips (1 to 3, 3 to 7 vertices, either sign of
the count, indexes 0 to 7, a u and a v after each index, 0 to 3 user words after the third vertex) are random; nj_flags'
bit 31 (the winding) and bit 17 (the uv scroll) are set on about half the calls each, and the scroll is random. The blocks go
to a 32-byte aligned buffer in the arena (the store queue is not RAM to the interpreter), words 4 and 5 of the polygon
blocks as they were."""
import struct

NJ_FLAGS, DRAW, CALC = 0x8C11EB6C, 0x8C11EB84, 0x8C11EB80
UV_U, UV_V = 0x8C0DA498, 0x8C0DA49C
CLIP, SCREEN = 0x8C11EB38, 0x8C11EB08
COUNTS = {}


def _k(name, n=25):
    c = COUNTS.get(name, 0)
    COUNTS[name] = c + 1
    return c % n


def _align(t, n):
    a = t.buf(n + 32)
    return a + (-a) % 32


def _fb(f):
    return struct.unpack('<I', struct.pack('<f', f))[0]


def vbuf(t, zmode=False):
    """8 entries; with zmode, 1/zn (word 3) is in front of the near clip, behind it, exactly 1.0 or 0 or negative"""
    r = t.rng
    words = []
    for _ in range(8):
        zn = r.uniform(1.05, 30)
        if zmode:
            zn = r.choice((zn, zn, zn, r.uniform(1.05, 5), 1.0, r.uniform(0.1, 0.95), r.uniform(-2, -0.1)))
        words += [_fb(zn), _fb(r.randrange(0, 5)), _fb(r.randrange(0, 5)), _fb(1.0 / zn),
                  r.getrandbits(32), _fb(r.uniform(0, 1)), _fb(r.uniform(-1, 1)), _fb(r.uniform(-1, 1))]
    return t.words(words)


def strips(t, uv=True, nmax=7):
    r = t.rng
    skip = r.randrange(4)
    ns = r.randrange(1, 4)
    out = []
    for _ in range(ns):
        n = r.randrange(3, nmax + 1)
        out.append(n if r.random() < 0.5 else -n)
        for k in range(n):
            out.append(r.randrange(0, 8))
            if uv:
                out += [r.randrange(-32768, 32768), r.randrange(-32768, 32768)]
            if k >= 2:
                out += [r.randrange(-32768, 32768) for _ in range(skip)]
    data = t.bytes(struct.pack('<%dh' % len(out), *out))
    return data, ns | skip << 14 | (r.getrandbits(16) << 16 if r.random() < 0.3 else 0)


def setup(t, scroll=None, k=0):
    r = t.rng
    t.poke32(DRAW, r.getrandbits(16))
    t.poke32(CALC, r.getrandbits(16))
    fl = r.getrandbits(32) & ~0x80020000
    if k % 11 != 3:
        fl &= ~0x10000                  # bit 16 drops the near clip's call
    xad, yad = r.uniform(100, 600), r.uniform(100, 600)
    for i, f in enumerate((xad, yad, r.uniform(100, 600), r.uniform(100, 400), 1.0 / xad, 1.0 / yad)):
        t.pokef(SCREEN + 4 * i, f)
    if k % 2:
        fl |= 0x80000000
    if scroll is None:
        scroll = (k // 2) % 2
    if scroll:
        fl |= 0x20000
    t.poke32(NJ_FLAGS, fl)
    t.pokef(UV_U, r.uniform(-2, 2))
    t.pokef(UV_V, r.uniform(-2, 2))
    t.ret = 'r0'


def njCnkSimpleTextureD8Env(t):
    setup(t, k=_k('a'))
    d, fl = strips(t)
    return [d, vbuf(t), fl, _align(t, 32 * 60)]


def njCnkSimpleTextureD8EnvPlain(t):
    setup(t, scroll=0, k=_k('b'))
    d, fl = strips(t)
    return [d, vbuf(t), fl, _align(t, 32 * 60)]
