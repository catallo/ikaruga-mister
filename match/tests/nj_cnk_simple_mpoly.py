"""tests for match/src/nj_cnk_simple_mpoly.c (tools/difftest.py; match/GUIDE.md says how they are written).

The screen-vertex buffer has 8 entries of 16 floats (64 bytes): zn (word 0) mostly over 1.0 (some under, negative, and for
some Clip tests exactly 1.0), x and y small integers half the time (so the cross products are sometimes 0) and otherwise any
screen position, 1/zn, the colour words 4 to 7, the view-space x and y at 8 and 9 (the Clip routines' facing test), the
normal at 10 and 11 (the environment forms' uv), and junk after. The strips (1 to 3 of 3 to 7 vertices, either sign of the
count, indexes 0 to 7, skip words after each vertex from the third) are random; the colour floats the callers pass (fr4 to
fr10) are random; the uv scroll (8C0DA498, 8C0DA49C) is random. The blocks go to a 32-byte aligned buffer in the arena.

The Clip routines call the game's NearClip (it runs in both runs). Its third vertex with zn exactly 1.0 reads stack words it
never wrote (match/GUIDE.md: uninitialised stack), and so does a first vertex with 1.0 (found by a difference in
njCnkSimpleMultiPolygonClip): so an entry whose zn is exactly 1.0 is only ever the middle vertex of a 3-vertex strip, where
no NearClip sees it as first or third. The DiffEnvClip and EnvClip tests leave exact 1.0 out altogether: their textured
NearClip reads stack words with 1.0 in the middle too. So the tests of `zn > 1.0` against `zn >= 1.0` at a triangle's first
and third vertex are not exercised (mutate.py's survivors, see the report); the middle vertex's is.
"""
import struct

from common import ARENA

NJ_FLAGS, DRAW, CALC, SCREEN = 0x8C11EB6C, 0x8C11EB84, 0x8C11EB80, 0x8C11EB08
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


def _vbuf(t, ints=False, zmode=0, one=False):
    """8 entries of 16 words: the screen entry, the colours, the view position, junk. zmode 0: all in front; 1: some not;
    2: any. one: some entries have zn exactly 1.0"""
    r = t.rng
    words = []
    for _ in range(8):
        if zmode == 0 or (zmode == 1 and r.random() < 0.7):
            zn = r.uniform(1.05, 5)
        elif zmode == 2:
            zn = r.choice((r.uniform(1.05, 5), r.uniform(0.1, 0.95), -r.uniform(0.1, 3)))
        else:
            zn = r.choice((r.uniform(0.1, 0.95), -r.uniform(0.1, 3)))
        if one and r.random() < 0.25:
            zn = 1.0
        x = float(r.randrange(0, 5)) if ints and r.random() < 0.5 else r.uniform(-300, 900)
        y = float(r.randrange(0, 5)) if ints and r.random() < 0.5 else r.uniform(-300, 800)
        words += [_fb(zn), _fb(x), _fb(y), _fb(1.0 / zn)]
        words += [_fb(r.uniform(-1, 1)) for _ in range(4)]
        words += [_fb(r.uniform(-300, 300)), _fb(r.uniform(-300, 300))]
        words += [r.getrandbits(32) for _ in range(6)]
    return t.words(words)


def _strips(t, base=None, skip=None, tail=True):
    """the strips; with base (the buffer, for its zn) an entry with zn exactly 1.0 is only the middle vertex of a 3-vertex strip
    (the only place it is never a triangle's first or third vertex). tail: skip words also after a strip's last vertex (the
    scroll forms); without it, none after the last (the game's no-scroll Env forms)"""
    r = t.rng
    zn = [struct.unpack_from('<f', t.mem, base - ARENA + 64 * k)[0] for k in range(8)] if base else [0.0] * 8
    skip = r.randrange(4) if skip is None else skip
    ns = r.randrange(1, 4)
    out = []
    for _ in range(ns):
        n = r.randrange(3, 8)
        out.append(n if r.random() < 0.5 else -n)
        for j in range(n):
            idx = r.randrange(0, 8)
            if zn[idx] == 1.0 and not (n == 3 and j == 1):
                idx = r.choice([i for i in range(8) if zn[i] != 1.0])
            out.append(idx)
            if j >= 2 and (tail or j < n - 1):
                out += [r.randrange(-32768, 32768) for _ in range(skip)]
    return t.bytes(struct.pack('<%dh' % len(out), *out)), ns | skip << 14


SCROLL_U, SCROLL_V = 0x8C0DA498, 0x8C0DA49C      # the uv scroll (_nj_uv_scroll_u_, _v_): the environment forms add 0.5 to them


def _scene(t):
    r = t.rng
    t.poke32(DRAW, r.getrandbits(16))
    t.poke32(CALC, r.getrandbits(16))
    t.poke32(NJ_FLAGS, r.getrandbits(32) & ~0x10000)
    t.pokef(SCROLL_U, r.uniform(-2, 2))
    t.pokef(SCROLL_V, r.uniform(-2, 2))
    t.ret = 'r0'
    return [t.f(-1.5, 1.5) for _ in range(4)] + [t.f(-0.5, 0.5) for _ in range(3)]


def njCnkSimpleMultiPolygon(t):
    k = _k('p', 40)
    fl = _scene(t)
    base = _vbuf(t, k % 3 == 0, zmode=k % 3)
    data, flags = _strips(t)
    return fl + [data, base, flags | (t.rng.getrandbits(16) << 16 if k % 4 == 0 else 0), _align(t, 32 * 60)]


def njCnkSimpleMultiPolygonClip(t):
    k = _k('c', 80)
    fl = _scene(t)
    base = _vbuf(t, k % 3 == 0, zmode=k % 4, one=k % 2 == 1)
    data, flags = _strips(t, base)
    return fl + [data, base, flags, _align(t, 32 * 60)]


njCnkSimpleMultiPolygon.calls = 40
njCnkSimpleMultiPolygonClip.calls = 80


def njCnkSimpleMultiPolygonDiffEnv(t):
    k = _k('d', 40)
    fl = _scene(t)
    base = _vbuf(t, k % 3 == 0, zmode=k % 3)
    data, flags = _strips(t)
    if k % 3 == 1:                       # the scroll on
        t.poke32(NJ_FLAGS, t.rng.getrandbits(32) | 0x20000)
    return fl + [data, base, flags, _align(t, 64 * 60)]


def njCnkSimpleMultiPolygonDiffEnvClip(t):
    # no exact 1.0 here: with one at the middle of a 3-vertex strip the game's textured NearClip reads stack words (see the
    # module's text); the other Clip tests keep it
    k = _k('dc', 80)
    fl = _scene(t)
    base = _vbuf(t, k % 3 == 0, zmode=k % 4, one=False)
    data, flags = _strips(t, base)
    if k % 3 == 1:
        t.poke32(NJ_FLAGS, t.rng.getrandbits(32) | 0x20000)
    return fl + [data, base, flags, _align(t, 64 * 60)]


njCnkSimpleMultiPolygonDiffEnvClip.calls = 80


def njCnkSimpleMultiPolygonEnv(t):
    k = _k('e', 40)
    r = t.rng
    t.poke32(DRAW, r.getrandbits(16))
    t.poke32(CALC, r.getrandbits(16))
    t.poke32(NJ_FLAGS, (r.getrandbits(32) & ~0x10000) | (0x20000 if k % 5 != 4 else 0))
    t.pokef(SCROLL_U, r.uniform(-2, 2))
    t.pokef(SCROLL_V, r.uniform(-2, 2))
    t.ret = 'r0'
    fl = [t.f(-1.5, 1.5)] + [t.f(-0.5, 0.5) for _ in range(3)]
    base = _vbuf(t, k % 3 == 0, zmode=k % 3)
    # the game's no-scroll form reads its strips with no skip words after a strip's last vertex (unlike the scroll form):
    # its strips have no skip words here, so both read the same data
    data, flags = _strips(t, skip=0 if k % 5 == 4 else None)
    return fl + [data, base, flags, _align(t, 64 * 60)]


njCnkSimpleMultiPolygonEnv.calls = 40


def njCnkSimpleMultiPolygonEnvNoScroll(t):
    """the no-scroll form (nj_flags bit 17 clear): the uv at 0.5, and no skip words after a strip's last vertex"""
    k = _k('n', 40)
    r = t.rng
    t.poke32(DRAW, r.getrandbits(16))
    t.poke32(CALC, r.getrandbits(16))
    t.poke32(NJ_FLAGS, r.getrandbits(32) & ~0x20000)
    t.pokef(SCROLL_U, r.uniform(-2, 2))
    t.pokef(SCROLL_V, r.uniform(-2, 2))
    t.ret = 'r0'
    fl = [t.f(-1.5, 1.5)] + [t.f(-0.5, 0.5) for _ in range(3)]
    base = _vbuf(t, k % 3 == 0, zmode=k % 3)
    data, flags = _strips(t, tail=False)
    return fl + [data, base, flags, _align(t, 64 * 60)]


njCnkSimpleMultiPolygonEnvNoScroll.calls = 40


def njCnkSimpleMultiPolygonEnvClip(t):
    # no exact 1.0 (see the module's text)
    k = _k('ec', 80)
    fl = [t.f(-1.5, 1.5)] + [t.f(-0.5, 0.5) for _ in range(3)]
    r = t.rng
    t.poke32(DRAW, r.getrandbits(16))
    t.poke32(CALC, r.getrandbits(16))
    t.poke32(NJ_FLAGS, (r.getrandbits(32) & ~0x10000) | (0x20000 if k % 3 == 1 else 0))
    t.pokef(SCROLL_U, r.uniform(-2, 2))
    t.pokef(SCROLL_V, r.uniform(-2, 2))
    t.ret = 'r0'
    base = _vbuf(t, k % 3 == 0, zmode=k % 4, one=False)
    data, flags = _strips(t, base)
    return fl + [data, base, flags, _align(t, 64 * 60)]


njCnkSimpleMultiPolygonEnvClip.calls = 80
