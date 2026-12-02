"""tests for match/src/twin_arm.c (tools/difftest.py; match/GUIDE.md says how they are written). The draw is shallow:
its matrix calls, models and sprites are noted with their arguments and given back nothing. The camera's work (the
distance at +8) is a made blob pointed to by DAT_8c1e7e90; the draw counts and the sprite flag are set by the test."""
import struct

CAM, DRAW_COUNT, SPRITE_FLAGS = 0x8C1E7E90, 0x8C200E24, 0x8C200E20
DRAW_COLOUR = 0x8C0DD998           # draw_color_a (sprite.h): its alpha is the byte at +3
SIGS = {
    'njPushMatrixEx': '', 'njPopMatrixEx': '', 'njTranslate': 'pfff', 'njRotateX': 'pi', 'njRotateZ': 'pi',
    'model_draw': 'ii>i', 'sprite_draw_pos': 'iipi>i',
}
CASES = [(a, b, c, d) for a in (0, 1) for b in (0, 1) for c in (0, 1) for d in (0, 2)]   # shorts, sprite flag, bit 1
_CALLS = {}


def _next(name):
    _CALLS[name] = _CALLS.get(name, 0) + 1
    return _CALLS[name] - 1


def twin_arm_draw(t):
    t.shallow = True
    s0, s1, flag, bit = CASES[_next('twin_arm_draw') % len(CASES)]
    cam = t.bytes(bytes(0x8) + struct.pack('<i', t.rng.randint(0, 3000)) + bytes(0x60))
    t.poke32(CAM, cam)
    t.poke32(DRAW_COUNT, t.rng.randrange(0x10000))
    t.poke32(SPRITE_FLAGS, flag)
    t.poke8(DRAW_COLOUR + 3, t.rng.randrange(256))
    t.poke8(DRAW_COLOUR + 4, t.rng.randrange(256))
    w = t.bytes(struct.pack('<iiHH', t.rng.randint(-0x8000, 0x8000), t.rng.randint(-0x8000, 0x8000), s0, s1))
    t.bytes(bytes(0x10))
    t.bytes(bytes(t.rng.getrandbits(8) for _ in range(0x40)))
    return [w]
