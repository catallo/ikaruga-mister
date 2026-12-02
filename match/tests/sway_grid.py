"""tests for match/src/sway_grid.c (tools/difftest.py; match/GUIDE.md says how they are written). part_b_make is a
recorder (it notes the record's first words and answers a made work with its room, or 0); the sway's place runs as the
game's code (njSin); sway_step runs with its area_burst_step (the probe, the burst and the sound are recorders)."""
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
    """a made family B work: its header (0x18) and 0x7C bytes of junk, its extra pointer at +0x78 to a room"""
    b = bytearray(t.rng.getrandbits(8) for _ in range(0x18 + 0x7C))
    struct.pack_into('<I', b, 0x18 + 0x78, t.buf(extra_size))
    return t.bytes(bytes(b)) + 0x18


def _calls(t, made):
    c = _Base(t)
    c.replace(_a('part_b_make'), '-i', ret=made, tag=1, mem=[(0, 6, 0, 4)])
    return c


def _room(t, phase=None, rx=None, ry=None):
    """a sway's room (0x24 bytes): the centre, the radii, the lift, the gate, the lift's angle and the phase"""
    f = t.rng.uniform
    b = bytearray(t.rng.getrandbits(8) for _ in range(0x24))
    struct.pack_into('<3f', b, 0, f(-40, 40), f(-40, 40), f(-20, 20))
    struct.pack_into('<2f', b, 0xC, f(-10, 10) if rx is None else rx, f(-10, 10) if ry is None else ry)
    struct.pack_into('<f', b, 0x14, f(-10, 10))
    struct.pack_into('<f', b, 0x18, f(-40, 40))
    struct.pack_into('<I', b, 0x20, t.rng.getrandbits(32) if phase is None else phase)
    return b


def sway_place(t):
    """a sway part's place: its phase (any angle), its last place"""
    b = bytearray(t.rng.getrandbits(8) for _ in range(0x18 + 0x7C))
    struct.pack_into('<I', b, 0x78, t.bytes(bytes(_room(t))))
    struct.pack_into('<3f', b, 4, *(t.rng.uniform(-40, 40) for _ in range(3)))
    t.ret = 'r0'
    return [t.bytes(bytes(0x18) + bytes(b)) + 0x18]


def sway_step(t):
    """a sway part: its state (0 to 3), its centre below or above its gate, its lift's angle (just under and over
    0x4000), culled or not; the area probe answers 0 or 1"""
    n = _next()
    c = _Base(t)
    c.replace(_a('area_probe'), 'p', ret=n % 2, tag=1)
    c.replace(_a('kill_burst'), 'fippi', ret=0, tag=2, mem=[(1, 3, 0, 4), (2, 3, 0, 4)])
    c.replace(_a('snd_shot_play'), 'pi', ret=0, tag=3, mem=[(0, 3, 0, 4)])
    b = bytearray(t.rng.getrandbits(8) for _ in range(0x18 + 0x7C))
    b[0] = (0, 1)[n % 2]
    b[0x68] = (0, 1, 2, 3, 0, 1, 2)[n % 7]
    struct.pack_into('<3f', b, 4, *(t.rng.uniform(-40, 40) for _ in range(3)))
    t.pokef(FRAME_TIME, t.rng.uniform(0.05, 0.5))
    room = _room(t, phase=t.rng.choice((0, 0x1FF0, 0x7F00, 0x3FFF)))
    struct.pack_into('<i', room, 0x1C, t.rng.choice((0, 0x3F80, 0x3FFF, 0x4000, 0x7F80)))
    struct.pack_into('<f', room, 0x18, (-60, 60, 5, -5)[n % 4])
    struct.pack_into('<f', room, 4, (-50, 50, 15.5, -15.5)[(n // 4) % 4])
    struct.pack_into('<I', b, 0x78, t.bytes(bytes(room)))
    t.ret = 'r0'
    return [t.bytes(bytes(0x18) + bytes(b)) + 0x18]


def sway_grid_make(t):
    """the grid of nine sway parts from a record (its place, the gate at +0x18); part_b_make answers a made work or 0"""
    made = _made(t, 0x24) if t.u32(0, 1) else 0
    _calls(t, made)
    b = bytearray(t.rng.getrandbits(8) for _ in range(0x40))
    struct.pack_into('<3f', b, 0, *(t.rng.uniform(-40, 40) for _ in range(3)))
    struct.pack_into('<f', b, 0x18, t.rng.uniform(-40, 40))
    return [t.bytes(bytes(b))]
