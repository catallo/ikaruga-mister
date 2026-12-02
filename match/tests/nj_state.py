"""tests for match/src/nj_state.c (tools/difftest.py; match/GUIDE.md says how they are written). The store queues
are not RAM to the interpreter (0xE0000000 is outside it), so the buffers the tests give the routines are in the
arena: a store to one is compared like any other."""
import struct

NJ_PARAM, NJ_BUF, NJ_END, NJ_VTX_WRITE = 0x8C11ECC8, 0x8C11ECCC, 0x8C11EF38, 0x8C11EF34
NJ_FLAGS, NJ_BACK_W, NJ_BACK_H = 0x8C11EB6C, 0x8C11EB30, 0x8C11EB34

# the Kamui callees' structs are on the routine's frame, compared as bytes (the frame is the game's size, so the
# junk under it is the same in both runs): the render state (156 bytes from the frame's 108), and the plane (the
# list of three pointers and the three vertices, 108 bytes from the frame's bottom)
SIGS = {
    'kmSetBackGroundRenderState': 'b156', 'kmSetBackGroundPlane': 'b108ii',
}


def _state(t, flags=None):
    """the PVR parameter block (8 random words), a buffer record with two buffers, the mode flags"""
    r = t.rng
    t.poke32(NJ_PARAM, t.words([r.getrandbits(32) for _ in range(8)]))
    t.poke32(NJ_BUF, t.words([t.buf(0x40), 0, t.buf(0x40), 0]))
    t.poke32(NJ_END, t.words([0, 0]))
    t.poke32(NJ_FLAGS, r.getrandbits(32) if flags is None else flags)


def _flags(t):
    """the colour flags: bit 10 and bit 12 each set or clear, with the others random"""
    return t.rng.choice((0, 0x400, 0x1000, 0x1400)) | (t.rng.getrandbits(32) & ~0x1400)


def njTextureFilterMode(t):
    _state(t)
    return [t.rng.choice((0, 0x2000, 0x4000, t.rng.getrandbits(32)))]


def njColorBlendingMode(t):
    _state(t)
    target = t.rng.choice((0, 1, t.rng.getrandbits(32)))
    mode = t.rng.choice((0, 0, t.rng.randrange(1, 12)))
    return [target, mode]


def njSetBackColor(t):
    """the background in three colours, on the frame of the routine: the Kamui calls are noted with their arguments"""
    t.shallow = True
    _state(t)
    t.pokef(NJ_BACK_W, t.rng.uniform(-400.0, 400.0))
    t.pokef(NJ_BACK_H, t.rng.uniform(-400.0, 400.0))
    return [t.rng.choice((0xFF000000, t.rng.getrandbits(32))) for _ in range(3)]


def njStartVertexNonTexOpaque(t):
    _state(t)
    t.ret = 'r0'
    return []


def njStartVertexNonTexTrans(t):
    _state(t)
    t.ret = 'r0'
    return []


def njStartVertexTexOpaque(t):
    _state(t)
    t.ret = 'r0'
    return []


def njStartVertexTexTrans(t):
    _state(t)
    t.ret = 'r0'
    return []


def njEndVertex(t):
    _state(t)
    return [t.rng.getrandbits(32)]


def njSetkmColorMode(t):
    """the mode word: bit 21 (the 0x2100000 test) and bit 20 set or clear, the flags in each of their four cases"""
    _state(t, _flags(t))
    return [t.rng.getrandbits(32)]


def njStartVertexNonTexSpriteOpaque(t):
    """the colour (any word) and the flags in both cases of bit 10: the header's bit 7 follows them"""
    _state(t, _flags(t))
    t.ret = 'r0'
    return [t.rng.getrandbits(32)]


def njStartVertexNonTexSpriteTrans(t):
    _state(t, _flags(t))
    t.ret = 'r0'
    return [t.rng.getrandbits(32)]
