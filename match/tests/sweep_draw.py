"""tests for match/src/sweep_draw.c (tools/difftest.py; match/GUIDE.md says how they are written)"""
import struct

SIGS = {
    'draw_blend': 'i', 'njDrawPolygon2DExStart': 'i', 'njDrawPolygon2DExSetData': 'b64i',
    'njDrawPolygon2DExEnd': '',
}


def sweep_bar_draw(t):
    t.shallow = True
    t.ret = None
    b = bytearray(t.rng.randrange(256) for _ in range(0x88))
    sweep = t.rng.choice((-5.0, 0.0, 639.9, 640.0, 640.5, 1040.0, t.rng.uniform(0.0, 1040.0)))
    struct.pack_into('<f', b, 0x84, sweep)
    return [t.bytes(bytes(0x18) + bytes(b)) + 0x18]
