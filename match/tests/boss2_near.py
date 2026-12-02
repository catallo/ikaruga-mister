"""tests for match/src/boss2_near.c (tools/difftest.py; match/GUIDE.md says how they are written). The draw is shallow:
the matrix calls, the model's draw and the camera's distance are noted with their arguments; the draw's answer (the
model's, given back by the test) is kept in the piece's culled byte."""
import struct

CAM = 0x8C1E7E90
SIGS = {
    'njPushMatrixEx': '', 'njPopMatrixEx': '', 'njTranslate': 'ifff', 'njRotateX': 'pi', 'njRotateY': 'pi',
    'njRotateZ': 'pi', 'njGetMatrix': 'p', 'obj_model_draw_motion': 'fiipi>i',
}
_CALLS = [0]


def _next():
    """which of the 25 calls this is"""
    _CALLS[0] += 1
    return _CALLS[0] % 25


def boss2_near_draw(t):
    t.ret = None
    t.shallow = True
    k = _next() - 1
    cam = t.bytes(bytes(0x20))
    t.poke32(cam + 8, t.rng.randint(-500, 500) & 0xFFFFFFFF)
    t.poke32(CAM, cam)
    b = bytearray(t.rng.getrandbits(8) for _ in range(0x18 + 0xD0))
    o = 0x18
    b[o] = 0
    struct.pack_into('<3f', b, o + 4, t.rng.uniform(-30, 30), t.rng.uniform(-30, 30), t.rng.uniform(-30, 30))
    struct.pack_into('<3I', b, o + 0x20, t.rng.getrandbits(16), t.rng.getrandbits(16), t.rng.getrandbits(16))
    struct.pack_into('<f', b, o + 0x6C, t.rng.uniform(0, 60) if k % 3 else 0.0)
    return [t.bytes(bytes(b)) + o]
