"""tests for match/src/hop_part.c (tools/difftest.py; match/GUIDE.md says how they are written). part_a_make is a
recorder (it notes the record's first words and answers a made work with its room, or 0); the arc's place runs as the
game's code (njCos, atan2f); hop_step runs alone on the part's work: its state, its top, its climb, its angle, culled."""
import struct

from model import _Calls as _Base

FRAME_TIME = 0x8C200DF4            # DAT_8c200df4: the frame's time (outside the program image: poked)
_CALLS = [0]


def _next():
    _CALLS[0] += 1
    return _CALLS[0] % 25


def _a(name):
    from main import _addr
    return _addr(name)


def _made(t, extra_size):
    """a made family A work: its header (0x18) and 0x7C bytes of junk, its extra pointer at +0x78 to a room"""
    b = bytearray(t.rng.getrandbits(8) for _ in range(0x18 + 0x7C))
    struct.pack_into('<I', b, 0x18 + 0x78, t.buf(extra_size))
    return t.bytes(bytes(b)) + 0x18


def _room(t, angle=None, top=None, h=None, vy=None):
    """a hop's room (0x24 bytes): the centre, the swing's radius, the climb, the top, the accel, the height, the angle"""
    f = t.rng.uniform
    b = bytearray(t.rng.getrandbits(8) for _ in range(0x24))
    struct.pack_into('<3f', b, 0, f(-40, 40), f(-40, 40), f(-20, 20))
    struct.pack_into('<f', b, 0xC, f(-10, 10))
    struct.pack_into('<f', b, 0x10, f(-4, 4) if vy is None else vy)
    struct.pack_into('<f', b, 0x14, f(-30, 30) if top is None else top)
    struct.pack_into('<f', b, 0x1C, f(-30, 30) if h is None else h)
    struct.pack_into('<I', b, 0x20, t.rng.getrandbits(32) if angle is None else angle)
    return b


def hop_place(t):
    """a hop's place: its angle (any), its climb (any), its last place"""
    b = bytearray(t.rng.getrandbits(8) for _ in range(0x18 + 0x7C))
    struct.pack_into('<I', b, 0x78, t.bytes(bytes(_room(t))))
    struct.pack_into('<3f', b, 4, *(t.rng.uniform(-40, 40) for _ in range(3)))
    t.ret = 'r0'
    return [t.bytes(bytes(0x18) + bytes(b)) + 0x18]


def hop_step(t):
    """a hop: its state (0 to 3), its height above or under its top, its angle (near the half turn or not), culled"""
    n = _next()
    f = t.rng.uniform
    b = bytearray(t.rng.getrandbits(8) for _ in range(0x18 + 0x7C))
    b[0] = (0, 1)[n % 2]
    b[0x68] = (0, 1, 2, 3, 0, 1, 2)[n % 7]
    struct.pack_into('<3f', b, 4, *(f(-40, 40) for _ in range(3)))
    angle = t.rng.choice((0, 0x7E00, 0x7FF0, 0x3000, 0x7F00))
    top = (-5.0, 5.0, 0.0)[n % 3]
    h = top if n % 4 == 0 else (-1, 1)[(n // 3) % 2] * 3.0    # the edge (h = top) now and then
    t.pokef(FRAME_TIME, t.rng.uniform(0.05, 0.5))
    room = _room(t, angle=angle, top=top, h=h, vy=t.rng.choice((-2.0, 1.5, 0.0, 3.0)))
    struct.pack_into('<I', b, 0x78, t.bytes(bytes(room)))
    t.ret = 'r0'
    return [t.bytes(bytes(0x18) + bytes(b)) + 0x18]


def hop_make(t):
    """a hop made from a record (its centre, the swing, the climb, the top): part_a_make answers a made work or 0"""
    made = _made(t, 0x24) if t.u32(0, 1) else 0
    c = _Base(t)
    c.replace(_a('part_a_make'), '-i', ret=made, tag=1, mem=[(0, 6, 0, 4)])
    t.pokef(FRAME_TIME, t.rng.uniform(0.05, 0.5))
    f = t.rng.uniform
    b = bytearray(t.rng.getrandbits(8) for _ in range(0x40))
    struct.pack_into('<3f', b, 0, f(-40, 40), f(-40, 40), f(-20, 20))
    struct.pack_into('<3f', b, 0x18, f(-10, 10), f(-4, 4), f(-30, 30))
    return [t.bytes(bytes(b))]
