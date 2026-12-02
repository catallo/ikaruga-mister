"""tests for match/src/spark_part.c (tools/difftest.py; match/GUIDE.md says how they are written). The makers'
part_b_make is a recorder (it notes the first words of the init record it is given and answers a made work, or 0);
the turned draw is shallow (its callees are noted); the orbit placement (8C0A867C) and spark_make run as the game's
code. spark_step runs alone: a spark's work, state, place, speed, timer and culled byte chosen by the call."""
import struct

from common import ARENA
from model import _Calls as _Base

SIGS = {'njPushMatrixEx': '', 'njPopMatrixEx': '', 'njUnitMatrix': 'p', 'njRotateZ': 'pi', 'part_b_draw': 'p'}
_CALLS = [0]


def _next():
    """which of the 25 calls this is, so each case comes up whatever the random numbers"""
    _CALLS[0] += 1
    return _CALLS[0] % 25


def _a(name):
    from main import _addr
    return _addr(name)


def _made(t, extra_size):
    """a made family B work: its header (0x18) and 0x7C bytes of junk, its extra pointer at +0x78 to a room"""
    room = t.buf(extra_size)
    b = bytearray(t.rng.getrandbits(8) for _ in range(0x18 + 0x7C))
    struct.pack_into('<I', b, 0x18 + 0x78, room)
    return t.bytes(bytes(b)) + 0x18


def _calls(t, made):
    """part_b_make is a recorder: it notes the first six words of the record given (x, y, z and the zeros; the rest
    is junk on the stack) and answers the made work or 0"""
    c = _Base(t)
    c.replace(_a('part_b_make'), '-i', ret=made, tag=1, mem=[(0, 6, 0, 4)])
    return c


def _record(t, flags=None):
    """an init record of 0x3C bytes: floats x, y, z, speed (+0x18), the flags byte (+0x38), kind +0x39 to +0x3D"""
    f = t.rng.uniform
    b = bytearray(t.rng.getrandbits(8) for _ in range(0x3C))
    struct.pack_into('<3f', b, 0, f(-40, 40), f(-40, 40), 0.0)
    struct.pack_into('<f', b, 0x18, f(-4, 4))
    b[0x38] = t.rng.getrandbits(8) if flags is None else flags
    return t.bytes(bytes(b))


def part_b_turned_draw(t):
    """the turned draw: its matrix pushed, turned about Z by -0x4000, its part's draw, popped"""
    t.shallow = True
    b = bytearray(t.rng.getrandbits(8) for _ in range(0x18 + 0x7C))
    return [t.bytes(bytes(b)) + 0x18]


def part_b_shot_make(t):
    """a turned shot from its record: a part made (or not), its room of 0x30 with the record's places and angles,
    its orbit placed as the game's code does"""
    made = _made(t, 0x30) if t.u32(0, 1) else 0
    _calls(t, made)
    t.ret = 'r0'
    f = t.rng.uniform
    src = bytearray(t.rng.getrandbits(8) for _ in range(0x3E))
    struct.pack_into('<3f', src, 0, f(-30, 30), f(-30, 30), f(-30, 30))
    struct.pack_into('<f', src, 0x18, f(-3, 3))
    return [t.bytes(bytes(src))]


def spark_step(t):
    """a spark: its state (0 to 3), its timer (around 75 and 240), its place (both sides of the middle), its sideways
    speed (under and over 0.2), its culled byte (0 or not)"""
    n = _next()
    b = bytearray(t.rng.getrandbits(8) for _ in range(0x18 + 0x7C))
    f = t.rng.uniform
    struct.pack_into('<3f', b, 4, (20 if (n // 5) % 2 == 0 else -20) * f(0.5, 1), f(-40, 40), f(-3, 3))
    struct.pack_into('<3f', b, 0x10, (0.2, -0.2, -0.3, 0.1, 0.3)[n % 5], f(-3, 3), f(-3, 3))
    b[0x68] = (0, 1, 2, 2, 3, 0, 1)[n % 7]
    b[0] = (0, 1)[n % 2]
    room = t.bytes(struct.pack('<HH', (0, 75, 76, 240, 241, 300)[n % 6], 0))
    struct.pack_into('<I', b, 0x78, room)
    t.ret = 'r0'
    return [t.bytes(bytes(0x18) + bytes(b)) + 0x18]


def spark_make(t):
    """a spark made at (x, y) with its sideways speed and flags: part_b_make answers a made work or 0"""
    made = _made(t, 2) if t.u32(0, 1) else 0
    _calls(t, made)
    t.ret = 'r0'
    return [t.u32(0, 255), t.f(-40, 40), t.f(-40, 40), t.f(-0.3, 0.3)]


def spark_side_make(t):
    """a spark at one of the four sides (0 to 3), its flags with the 0x80 bit both ways"""
    made = _made(t, 2) if t.u32(0, 1) else 0
    _calls(t, made)
    return [_next() % 6, t.rng.getrandbits(8), t.f(-40, 40)]


def spark_rec_make(t):
    """a spark from an init record (its x, y, speed and flags)"""
    made = _made(t, 2) if t.u32(0, 1) else 0
    _calls(t, made)
    t.ret = 'r0'
    return [_record(t)]
