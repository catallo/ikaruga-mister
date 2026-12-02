"""tests for match/src/nj_draw2d.c (tools/difftest.py; match/GUIDE.md says how they are written). The vertex blocks
are in the arena (the store queues are not RAM to the interpreter); the words of a block the routine leaves alone
are the same junk in both runs, so a store it should not make shows."""
import struct

NJ_PARAM, NJ_BUF, NJ_END, NJ_VTX_WRITE = 0x8C11ECC8, 0x8C11ECCC, 0x8C11EF38, 0x8C11EF34
NJ_FLAGS = 0x8C11EB6C


def _state(t):
    """the PVR parameter block, a buffer record with two buffers, the end word, the mode flags, and the write
    pointer at a fresh block (the 2D routines write there)"""
    r = t.rng
    t.poke32(NJ_PARAM, t.words([r.getrandbits(32) for _ in range(8)]))
    t.poke32(NJ_BUF, t.words([t.buf(0x40), 0, t.buf(0x40), 0]))
    t.poke32(NJ_END, t.words([0, 0]))
    t.poke32(NJ_FLAGS, r.choice((0, 0x400, 0x1000, 0x1400, r.getrandbits(32))))
    t.poke32(NJ_VTX_WRITE, t.buf(0x20 * 8))


def _vertices(t, n, words):
    """n vertices of words 32-bit words each, random (the words are data, the floats need not be sane)"""
    return t.bytes(b''.join(struct.pack('<I', t.rng.getrandbits(32)) for _ in range(n * words)))


def njDrawTexture2DExStart(t):
    _state(t)
    return [t.rng.choice((0, 1, t.rng.getrandbits(32)))]


def njDrawTexture2DExEnd(t):
    _state(t)
    return []


def njDrawTexture2DExSetData(t):
    """count textured vertices (at least 2; the game's loop never ends for fewer) into the write pointer"""
    _state(t)
    count = t.rng.randrange(2, 6)
    return [_vertices(t, count, 6), count]


def njDrawPolygon2DExStart(t):
    _state(t)
    return [t.rng.choice((0, 1, t.rng.getrandbits(32)))]


def njDrawPolygon2DExEnd(t):
    _state(t)
    return []


def njDrawPolygon2DExSetData(t):
    """count plain vertices (at least 2) into the write pointer"""
    _state(t)
    count = t.rng.randrange(2, 6)
    return [_vertices(t, count, 4), count]
