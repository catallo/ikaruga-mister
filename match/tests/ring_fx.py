"""tests for match/src/ring_fx.c (tools/difftest.py; match/GUIDE.md says how they are written)"""
import struct

from common import ARENA
from model import _Calls

WAVE_CREATE = 0x8C08CAA0

SIGS = {
    'wave_create': 'b52i>p', 'njPushMatrixEx': '', 'njPopMatrixEx': '', 'njSetMatrix': 'pp', 'hud_point_place': 'p',
    'sprite_draw_here_z': 'fiib8i',
}


def _spec(t):
    """wave_create is replaced by a recorder that notes the spec and what its pointers point at: the stack words
    round it (the two factors and two scales before it, the three angles after it, as the game lays them out)"""
    c = _Calls(t)
    c.replace(WAVE_CREATE, 'pi', 0, 1, mem=((0, 13, 0, 4), (0, 4, 0xF0, 4), (0, 3, 0x34, 4)))


def wave_ring_in(t):
    _spec(t)
    t.ret = None
    return [t.floats(3, -30, 30), t.f(0.5, 40.0)]


def wave_ring_out(t):
    _spec(t)
    t.ret = None
    return [t.floats(3, -30, 30), t.f(0.5, 40.0)]


def ring_task_draw(t):
    t.shallow = True
    t.ret = None
    b = bytearray(0x7C)
    struct.pack_into('<16f', b, 8, *(t.rng.uniform(-1, 1) for _ in range(16)))
    struct.pack_into('<2f', b, 0x48, t.rng.uniform(0.5, 5), t.rng.uniform(0.5, 5))
    b[0x50] = t.rng.choice((0, 1, 2, 3, 0))
    b[0x51] = t.u32(0, 255)
    b[0x52] = t.u32(0, 255)
    struct.pack_into('<3f', b, 0x58, t.rng.uniform(-3, 3), t.rng.uniform(-3, 3), t.rng.uniform(-3, 3))
    struct.pack_into('<f', b, 0x70, t.rng.uniform(0.5, 30))
    b[0x74] = t.u32(0, 255)
    return [t.bytes(bytes(0x18) + bytes(b)) + 0x18]
