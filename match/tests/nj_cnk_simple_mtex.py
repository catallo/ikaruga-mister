"""tests for match/src/nj_cnk_simple_mtex.c (tools/difftest.py; match/GUIDE.md says how they are written). The screen-vertex buffer
has 8 entries of 16 words (zn, x, y, 1/zn, four light terms, two words the normal's, the rest; the light terms and the normal
are floats on most entries and any bits on the others); x and y are small integers, so the cross products are of both signs
(and sometimes 0). The strips (1 to 3, 3 to 7 vertices, either sign of the count, indexes 0 to 7) have an index, a u and a v of
any 16 bits, and each of the skip words 0 to 3 after the third vertex; nj_flags bit 31 is set on some calls, bit 17 (the uv
scroll) on about half, and the scroll's two floats (8C0DA498, 8C0DA49C) are poked. The blocks go to a 32-byte aligned buffer in
the arena (the store queue is not RAM to the interpreter). The Diff and environment forms have fmac in their colour and texture
words: the harness reruns those with the product rounded, as our fmul and fadd do.

The Clip forms run the game's textured near clips inside (deep). About a quarter of their entries have zn exactly 1.0
(_vbuf_one), but only as the middle vertex of a 3-vertex strip: the game's near clip reads stack words it never wrote when it
is given such a vertex as its third (match/GUIDE.md: uninitialised stack), and as its first it gives other results than ours
(match/tests/nj_cnk_simple_mpoly.py). So the first and third vertices' '> 1.0' tests with zn exactly 1.0 are not exercised."""
import struct

from common import ARENA

NJ_FLAGS, DRAW, CALC = 0x8C11EB6C, 0x8C11EB84, 0x8C11EB80
UV_SCROLL_U, UV_SCROLL_V = 0x8C0DA498, 0x8C0DA49C


def _align(t, n):
    a = t.buf(n + 32)
    return a + (-a) % 32


def _fb(f):
    return struct.unpack('<I', struct.pack('<f', f))[0]


def _word(r, lo, hi):
    return _fb(r.uniform(lo, hi)) if r.random() < 0.7 else r.getrandbits(32)


def _vbuf(t):
    r = t.rng
    words = []
    for _ in range(8):
        zn = r.uniform(0.1, 5)
        words += [_fb(zn), _fb(float(r.randrange(0, 5))), _fb(float(r.randrange(0, 5))), _fb(1.0 / zn)]
        words += [_word(r, -1.5, 1.5) for _ in range(4)]
        words += [_fb(r.uniform(-2, 2)), r.getrandbits(32)]
        words += [_word(r, -1.0, 1.0), _word(r, -1.0, 1.0)]
        words += [r.getrandbits(32) for _ in range(4)]
    return t.words(words)


def _strips(t, skip_after_last=True):
    """the strips; the skip words follow the third vertex and each later one, or (skip_after_last False) each but the
    strip's last: the game's environment form without the uv scroll (_njCnkSimpleMultiTextureEnv) reads them that way"""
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
            if k >= 2 and (skip_after_last or k < n - 1):
                out += [r.randrange(-32768, 32768) for _ in range(skip)]
    data = t.bytes(struct.pack('<%dh' % len(out), *out))
    return data, ns | skip << 14 | (r.getrandbits(16) << 16 if r.random() < 0.3 else 0)


def _floats(t, k):
    """scale, m0, o0, o1, o2 (the plain form)"""
    scale = 0.00390625 if k % 2 else 0.0009765625
    return [t.f(scale, scale), t.f(0.2, 1.5), t.f(-0.3, 0.6), t.f(-0.3, 0.6), t.f(-0.3, 0.6)]


def _set(t, k):
    """the Diff form's factors: m0 to m3, o0 to o2"""
    return [t.f(0.2, 1.5), t.f(0.2, 1.5), t.f(0.2, 1.5), t.f(0.2, 1.5), t.f(-0.3, 0.6), t.f(-0.3, 0.6), t.f(-0.3, 0.6)]


def _scroll(t):
    r = t.rng
    t.pokef(UV_SCROLL_U, r.uniform(-0.5, 0.5))
    t.pokef(UV_SCROLL_V, r.uniform(-0.5, 0.5))


def _flags(t):
    t.poke32(NJ_FLAGS, t.rng.getrandbits(32))


def _counts(t):
    t.poke32(DRAW, t.rng.getrandbits(16))
    t.poke32(CALC, t.rng.getrandbits(16))


def njCnkSimpleMultiTexture(t):
    r = t.rng
    k = COUNTS.get('t', 0)
    COUNTS['t'] = k + 1
    t.poke32(DRAW, r.getrandbits(16))
    t.poke32(CALC, r.getrandbits(16))
    t.poke32(NJ_FLAGS, r.getrandbits(32))
    t.ret = 'r0'
    base = _vbuf(t)
    data, flags = _strips(t)
    return _floats(t, k) + [data, base, flags, _align(t, 92 * 160)]


def njCnkSimpleMultiTextureDiff(t):
    k = COUNTS.get('d', 0)
    COUNTS['d'] = k + 1
    _counts(t)
    _flags(t)
    t.ret = 'r0'
    scale = 0.00390625 if k % 2 else 0.0009765625
    fl = [t.f(scale, scale)] + _set(t, k)
    base = _vbuf(t)
    data, flags = _strips(t)
    return fl + [data, base, flags, _align(t, 92 * 160)]


def njCnkSimpleMultiTextureDiffEnv(t):
    k = COUNTS.get('e', 0)
    COUNTS['e'] = k + 1
    _counts(t)
    _flags(t)
    _scroll(t)
    t.ret = 'r0'
    base = _vbuf(t)
    data, flags = _strips(t)
    return _set(t, k) + [data, base, flags, _align(t, 92 * 160)]


def njCnkSimpleMultiTextureEnv(t):
    k = COUNTS.get('v', 0)
    COUNTS['v'] = k + 1
    _counts(t)
    bits = t.rng.getrandbits(32)
    t.poke32(NJ_FLAGS, bits)
    _scroll(t)
    t.ret = 'r0'
    base = _vbuf(t)
    data, flags = _strips(t, skip_after_last=bool(bits & 0x20000))
    return [t.f(0.2, 1.5), t.f(-0.3, 0.6), t.f(-0.3, 0.6), t.f(-0.3, 0.6)] + [data, base, flags, _align(t, 92 * 160)]


COUNTS = {}
njCnkSimpleMultiTexture.calls = 25
njCnkSimpleMultiTextureDiff.calls = 25
njCnkSimpleMultiTextureDiffEnv.calls = 25
njCnkSimpleMultiTextureEnv.calls = 25


def njCnkSimpleMultiTextureEnvNoScroll(t):
    """the no-scroll form (nj_flags bit 17 clear): the texture coordinates at 0.5 and the normal's, and no skip words after a
    strip's last vertex"""
    _counts(t)
    t.poke32(NJ_FLAGS, t.rng.getrandbits(32) & ~0x20000)
    _scroll(t)
    t.ret = 'r0'
    base = _vbuf(t)
    data, flags = _strips(t, skip_after_last=False)
    return [t.f(0.2, 1.5), t.f(-0.3, 0.6), t.f(-0.3, 0.6), t.f(-0.3, 0.6)] + [data, base, flags, _align(t, 92 * 160)]


njCnkSimpleMultiTextureEnvNoScroll.calls = 25


def _vbuf_one(t):
    """_vbuf, with about a fifth of the entries' zn exactly 1.0 and some just over it (the Clip forms' 'in front' edge)"""
    r = t.rng
    words = []
    for _ in range(8):
        x = r.random()
        zn = 1.0 if x < 0.2 else (r.uniform(1.0001, 1.2) if x < 0.35 else r.uniform(0.1, 5))
        words += [_fb(zn), _fb(float(r.randrange(0, 5))), _fb(float(r.randrange(0, 5))), _fb(1.0 / zn)]
        words += [_word(r, -1.5, 1.5) for _ in range(4)]
        words += [_fb(r.uniform(-2, 2)), r.getrandbits(32)]
        words += [_word(r, -1.0, 1.0), _word(r, -1.0, 1.0)]
        words += [r.getrandbits(32) for _ in range(4)]
    return t.words(words)


def _strips_clip(t, base):
    """_strips, but an entry with zn exactly 1.0 is used only as the middle vertex of a 3-vertex strip (the one place where no
    near clip sees it as a triangle's first or third vertex: match/tests/nj_cnk_simple_mpoly.py says why)"""
    r = t.rng
    zn = [struct.unpack_from('<f', t.mem, base - ARENA + 64 * k)[0] for k in range(8)]
    skip = r.randrange(4)
    ns = r.randrange(1, 4)
    out = []
    for _ in range(ns):
        n = r.randrange(3, 8)
        out.append(n if r.random() < 0.5 else -n)
        for k in range(n):
            idx = r.randrange(0, 8)
            if zn[idx] == 1.0 and not (n == 3 and k == 1):
                idx = r.choice([i for i in range(8) if zn[i] != 1.0])
            out.append(idx)
            out += [r.randrange(-32768, 32768), r.randrange(-32768, 32768)]
            if k >= 2:
                out += [r.randrange(-32768, 32768) for _ in range(skip)]
    data = t.bytes(struct.pack('<%dh' % len(out), *out))
    return data, ns | skip << 14 | (r.getrandbits(16) << 16 if r.random() < 0.3 else 0)


def njCnkSimpleMultiTextureClip(t):
    k = COUNTS.get('tc', 0)
    COUNTS['tc'] = k + 1
    r = t.rng
    t.poke32(DRAW, r.getrandbits(16))
    t.poke32(CALC, r.getrandbits(16))
    t.poke32(NJ_FLAGS, r.getrandbits(32))
    t.ret = 'r0'
    base = _vbuf_one(t)
    data, flags = _strips_clip(t, base)
    return _floats(t, k) + [data, base, flags, _align(t, 92 * 160)]


def njCnkSimpleMultiTextureDiffClip(t):
    k = COUNTS.get('dc', 0)
    COUNTS['dc'] = k + 1
    _counts(t)
    _flags(t)
    t.ret = 'r0'
    scale = 0.00390625 if k % 2 else 0.0009765625
    fl = [t.f(scale, scale)] + _set(t, k)
    base = _vbuf_one(t)
    data, flags = _strips_clip(t, base)
    return fl + [data, base, flags, _align(t, 92 * 160)]


def njCnkSimpleMultiTextureDiffEnvClip(t):
    k = COUNTS.get('ec', 0)
    COUNTS['ec'] = k + 1
    _counts(t)
    _flags(t)
    _scroll(t)
    t.ret = 'r0'
    base = _vbuf_one(t)
    data, flags = _strips_clip(t, base)
    return _set(t, k) + [data, base, flags, _align(t, 92 * 160)]


def njCnkSimpleMultiTextureEnvClip(t):
    k = COUNTS.get('vc', 0)
    COUNTS['vc'] = k + 1
    _counts(t)
    t.poke32(NJ_FLAGS, t.rng.getrandbits(32))
    _scroll(t)
    t.ret = 'r0'
    base = _vbuf_one(t)
    data, flags = _strips_clip(t, base)
    return [t.f(0.2, 1.5), t.f(-0.3, 0.6), t.f(-0.3, 0.6), t.f(-0.3, 0.6)] + [data, base, flags, _align(t, 92 * 160)]


njCnkSimpleMultiTextureClip.calls = 25
njCnkSimpleMultiTextureDiffClip.calls = 25
njCnkSimpleMultiTextureDiffEnvClip.calls = 25
njCnkSimpleMultiTextureEnvClip.calls = 25
