"""tests for match/src/ring_shot.c (tools/difftest.py; match/GUIDE.md says how they are written). A shot is a family B
part: its work is 0x7C bytes with its room (0x18: the circle's centre, radius, angle and timer) at +0x7C, its extra
pointer at +0x78, and its task header before it. part_b_make is a recorder (it notes the centre it is given and the
angle, and answers a made work with its place from the centre, or 0). ring_shot_place and ring_shot_step run as the
game's."""
import struct

from common import ARENA
from model import _Calls

PART_B_MAKE = 0x8C09419C
_CALLS = [0]


def _next():
    """the call's number, 0 to 24 over the 25 calls"""
    _CALLS[0] += 1
    return (_CALLS[0] - 1) % 25


def _shot(t, k, culled, timer):
    """a shot's work with its header (junk) and its room (centre, radius, angle, timer), its extra pointer set to the
    room; returns the work's address"""
    f = t.rng.uniform
    w = bytearray(t.rng.getrandbits(8) for _ in range(0x7C + 0x18))
    w[0] = culled
    w[0x69] = t.rng.getrandbits(8)
    struct.pack_into('<3f', w, 4, f(-100, 100), f(-100, 100), f(-100, 100))
    struct.pack_into('<3f', w, 0x10, f(-3, 3), f(-3, 3), f(-3, 3))
    room = 0x7C
    struct.pack_into('<3f', w, room, f(-100, 100), f(-100, 100), f(-100, 100))
    struct.pack_into('<f', w, room + 0xC, f(0, 20))
    struct.pack_into('<i', w, room + 0x10, t.rng.randrange(0x10000) if k % 4 else t.u32(-0x8000, 0x8000))
    struct.pack_into('<h', w, room + 0x14, timer)
    a = t.bytes(bytes(0x18) + bytes(w)) + 0x18
    struct.pack_into('<I', t.mem, a - ARENA + 0x78, a + room)
    return a


def ring_shot_make(t):
    """the part made (its place from the centre, its room set) or 0 when the recorder gives none"""
    k = _next()
    c = _Calls(t)
    src = struct.pack('<3f', t.rng.uniform(-100, 100), t.rng.uniform(-100, 100), t.rng.uniform(-100, 100))
    made = 0
    if k % 3:
        w = bytearray(t.rng.getrandbits(8) for _ in range(0x18 + 0x7C + 0x18))
        struct.pack_into('<3f', w, 0x18 + 4, *struct.unpack('<3f', src))
        made = t.bytes(bytes(w)) + 0x18
        struct.pack_into('<I', t.mem, made - ARENA + 0x78, made + 0x7C)
    c.replace(PART_B_MAKE, 'pi', ret=made, tag=1, mem=[(0, 3, 0, 4)])
    t.ret = 'r0'
    return [t.bytes(src), t.u32(-0x8000, 0x8000)]


def ring_shot_place(t):
    """a shot's place on its circle: the angle as it is, a few round, the radius 0 and not"""
    k = _next()
    t.ret = None
    return [_shot(t, k, 0, 0)]


def ring_shot_step(t):
    """a shot, culled or not, its timer at 16 (the bit is cleared) and not"""
    k = _next()
    t.ret = 'r0'
    culled = (0, 1, 0)[k % 3]
    timer = 16 if k % 2 == 0 else t.u32(0, 40)
    return [_shot(t, k, culled, timer)]
