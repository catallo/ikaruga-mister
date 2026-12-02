"""tests for match/src/nj_cnk_mtex.c (tools/difftest.py; match/GUIDE.md says how they are written): as nj_cnk_mpoly.py for
the textured strips: the strips have a u and v (any 16 bits) after each index, and the colour floats the callers pass
(fr4 to fr8: the alpha factor, three colour terms, the scale of u and v). The NearClip routine's two last floats are on the
stack: the test pokes them at the stack's top (8CFF0000, 8CFF0004)."""
import struct

import nj_cnk_mpoly as P

COUNTS = {}


def _k(name, n):
    c = COUNTS.get(name, 0)
    COUNTS[name] = c + 1
    return c % n


def _align(t, n):
    a = t.buf(n + 32)
    return a + (-a) % 32


def _strips(t):
    r = t.rng
    skip = r.randrange(4)
    ns = r.randrange(1, 4)
    out = []
    for _ in range(ns):
        n = r.randrange(3, 7)
        out.append(n if r.random() < 0.5 else -n)
        for j in range(n):
            out += [r.randrange(0, 8), r.randrange(-32768, 32768), r.randrange(-32768, 32768)]
            if j >= 2:
                out += [r.randrange(-32768, 32768) for _ in range(skip)]
    return t.bytes(struct.pack('<%dh' % len(out), *out)), ns | skip << 14


def _floats(t, k):
    r = t.rng
    scale = 0.00390625 if k % 2 else 0.0009765625
    return [t.f(0.2, 1.5), t.f(-0.3, 0.6), t.f(-0.3, 0.6), t.f(-0.3, 0.6), t.f(scale, scale)]


def njCnkEasyMultiTexture(t):
    k = _k('t', 40)
    P._scene(t, k, False)
    data, flags = _strips(t)
    return _floats(t, k) + [data, P._vbuf(t, k, False), flags | (t.rng.getrandbits(16) << 16 if k % 3 == 0 else 0),
                            _align(t, 64 * 40)]


def njCnkEasyMultiTextureClip(t):
    k = _k('c', 80)
    P._scene(t, k, False)
    data, flags = _strips(t)
    return _floats(t, k) + [data, P._vbuf(t, k, True), flags, _align(t, 64 * 40)]


def njCnkEasyMultiTextureNearClip(t):
    k = _k('n', 200)
    P._scene(t, k, True)
    uv = [t.f(-100.0, 1000.0) for _ in range(6)]
    for i in range(2):                  # the green and blue terms: the first two stack words (the stack is at 8CFF0000 on entry)
        t.poke32(0x8CFF0000 + 4 * i, struct.unpack('<I', struct.pack('<f', t.rng.uniform(-0.3, 1.6)))[0])
    return uv + [t.f(0.2, 1.5), t.f(-0.3, 1.6)] + P._triangle(t, k) + [_align(t, 64 * 5)]


njCnkEasyMultiTexture.calls = 40
njCnkEasyMultiTextureClip.calls = 80
njCnkEasyMultiTextureNearClip.calls = 200
