"""tests for match/src/nj_cnk_simple_tex.c (tools/difftest.py; match/GUIDE.md says how they are written). The screen-vertex
buffer has 8 entries of 8 words (zn, x, y, 1/zn, intensity, specular, two more); x and y are small integers, so the cross
products are of both signs (and sometimes 0), the intensity and the ambient are random (the clamp goes both ways); the
strips (1 to 3, 3 to 7 vertices, either sign of the count, indexes 0 to 7) have a u and v of any 16 bits after each index
and each of the user-word counts 0 to 3 after the third vertex; nj_flags bit 31 is set on some calls. The blocks go to a 32-byte aligned buffer in the arena (the store queue is not RAM to the interpreter), words 4 and 5 as they
were where not written."""
import struct

NJ_FLAGS, DRAW, CALC = 0x8C11EB6C, 0x8C11EB84, 0x8C11EB80
UV_U, UV_V = 0x8C0DA498, 0x8C0DA49C


def _align(t, n):
    a = t.buf(n + 32)
    return a + (-a) % 32


def _fb(f):
    return struct.unpack('<I', struct.pack('<f', f))[0]


def _vbuf(t):
    r = t.rng
    words = []
    for _ in range(8):
        words += [r.getrandbits(32), _fb(r.randrange(0, 5)), _fb(r.randrange(0, 5)), _fb(r.uniform(0, 1)),
                  r.choice((_fb(r.uniform(-1, 1)), r.getrandbits(32))), _fb(r.uniform(0, 1)), r.getrandbits(32),
                  r.getrandbits(32)]
    return t.words(words)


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


def _common(t, lit):
    r = t.rng
    t.poke32(DRAW, r.getrandbits(16))
    t.poke32(CALC, r.getrandbits(16))
    t.poke32(NJ_FLAGS, r.getrandbits(32))
    t.ret = 'r0'
    base = _vbuf(t)
    data, flags = _strips(t)
    f = [t.f(-0.5, 0.5)] if lit else []
    return f + [_scale(t), data, base, flags, _align(t, 32 * 60)]


def njCnkSimpleTexture(t):
    return _common(t, True)


def njCnkSimpleTextureD8(t):
    return _common(t, False)


def njCnkSimpleTextureD8Db(t):
    return _common(t, False)


def njCnkSimpleTextureDb(t):
    return _common(t, True)
