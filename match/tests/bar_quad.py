"""tests for match/src/bar_quad.c (tools/difftest.py; match/GUIDE.md says how they are written)"""
import struct

SIGS = {'draw_blend': 'i', 'njDrawPolygon': 'pii'}
G_ATTRACT = 0x8C174E48


def bar_quad_set(t):
    return [t.buf(0x40), t.rng.getrandbits(32), t.rng.choice((0, 400, 0xFFFF, t.u32(0, 0xFFFF))),
            t.rng.choice((0, 400, 0xFFFF, t.u32(0, 0xFFFF)))]


def stage_bar_draw(t):
    t.shallow = True
    t.ret = None
    t.poke8(G_ATTRACT, t.rng.choice((0, 0, 0, 1)))
    b = bytearray(0xC8)
    struct.pack_into('<HHH', b, 0xC0, t.rng.choice((0, 0, 5, 100)), t.rng.choice((0, 399, 400, 401, 123)), 0)
    b[0xC6] = t.rng.choice((0, 1, 2, 2, 3, 1))
    return [t.bytes(bytes(b))]
