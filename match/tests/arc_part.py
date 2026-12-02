"""tests for match/src/arc_part.c (tools/difftest.py; match/GUIDE.md says how they are written). arc_place runs deep
(its sines and cosines are the game's own). arc_make's callee part_b_make is a recorder: it notes what it was given and
answers a made work (its extra room after it) or 0; arc_place runs inside it as the game's code."""
import struct

from model import _Calls as _Base

SIGS = {'part_b_make': 'pi>p'}


def _a(name):
    from main import _addr
    return _addr(name)


def _record(t):
    """an arc record of 0x40 bytes: the centre and radius floats, the bytes of the angle, rate and sign"""
    f = t.rng.uniform
    b = bytearray(t.rng.getrandbits(8) for _ in range(0x40))
    struct.pack_into('<3f', b, 0x00, f(-30, 30), f(-30, 30), f(-30, 30))
    struct.pack_into('<f', b, 0x18, f(-40, 40))
    b[0x3D] = t.rng.choice((0, 0, 1))
    b[0x3F] = t.rng.choice((0, 1, 2, 3))
    return t.bytes(bytes(b))


def _made(t):
    """a made work with its extra room (0x30) after the 0x7C work, its pointer at +0x78"""
    room = t.buf(0x30)
    w = t.buf(0x18 + 0x7C) + 0x18
    t.poke32(w + 0x78, room)
    return w


def _arc_work(t):
    """a PartB whose extra room is at +0x78: its fields random, its place and radius angles random"""
    room = bytearray(t.rng.getrandbits(8) for _ in range(0x30))
    struct.pack_into('<3f', room, 4, *(t.rng.uniform(-30, 30) for _ in range(3)))
    struct.pack_into('<f', room, 0x10, t.rng.uniform(-40, 40))
    struct.pack_into('<ii', room, 0x18, t.rng.randint(-0x8000, 0x8000), t.rng.randint(-0x8000, 0x8000))
    b = bytearray(t.rng.getrandbits(8) for _ in range(0x7C))
    struct.pack_into('<3f', b, 4, *(t.rng.uniform(-30, 30) for _ in range(3)))
    struct.pack_into('<f', b, 0x6C, 0.0)
    b[0x69] = t.rng.choice((0, 4, 0xFF))
    struct.pack_into('<I', b, 0x78, t.bytes(bytes(room)))
    return t.bytes(bytes(0x18) + bytes(b)) + 0x18


def arc_place(t):
    """deep: the place's angles, radius and centre; the radius angle goes on by 0x180"""
    t.ret = None
    return [_arc_work(t), t.f(-60.0, 60.0)]


def arc_make(t):
    t.ret = 'r0'
    src = _record(t)
    made = _made(t) if t.u32(0, 1) else 0
    c = _Base(t)
    c.replace(_a('part_b_make'), 'pi>p', ret=made, tag=1)
    return [src]


CAMERA_PTR = 0x8C1E7E90             # DAT_8c1e7e90: the camera's work (a pointer; its byte 0 is 'on')
# (state, camera on, timer, culled, angle): every branch of the turned shot's step, in 25 calls
TURNED_CASES = [(0, 0, 0, 0, 0x1000), (0, 1, 0, 0, 0x1000), (1, 0, 0, 0, 0x2000), (1, 0, 749, 0, 0x3FF0),
                (1, 0, 100, 0, 0x4000), (2, 0, 0, 0, 0x3FF0), (2, 0, 0, 1, 0x4000), (3, 0, 0, 0, 0),
                (2, 0, 0, 0, 0x3F00), (0, 1, 0, 1, 0x3FA0)]
_TCASE = [0]


def turned_shot_step(t):
    """a turned shot's work: its state, its camera (the byte the game's camera pointer leads to), its timer, speed,
    angles and rate in its room (ShotExtra, 0x30 bytes at +0x78), its place. Deep: arc_place runs as the game's code"""
    f = t.rng.uniform
    state, on, timer, culled, angle = TURNED_CASES[_TCASE[0] % len(TURNED_CASES)]
    _TCASE[0] += 1
    room = bytearray(t.rng.getrandbits(8) for _ in range(0x30))
    struct.pack_into('<H', room, 2, timer)
    struct.pack_into('<3f', room, 4, *(f(-30, 30) for _ in range(3)))
    struct.pack_into('<f', room, 0x10, f(-40, 40))
    struct.pack_into('<f', room, 0x14, f(-4, 4))
    struct.pack_into('<i', room, 0x24, angle)
    struct.pack_into('<I', room, 0x1C, t.rng.getrandbits(32))
    struct.pack_into('<h', room, 0x20, t.rng.randint(-0x800, 0x800))
    struct.pack_into('<f', room, 0x28, f(-0.5, 0.5))
    b = bytearray(t.rng.getrandbits(8) for _ in range(0x7C))
    b[0] = culled
    b[0x68] = state
    struct.pack_into('<3f', b, 4, *(f(-30, 30) for _ in range(3)))
    struct.pack_into('<I', b, 0x78, t.bytes(bytes(room)))
    t.poke32(CAMERA_PTR, t.bytes(struct.pack('<B', on) + bytes(0x10)))
    t.ret = 'r0'
    return [t.bytes(bytes(0x18) + bytes(b)) + 0x18]


# (kind, state, culled, pos x, pos y, cy, cz, radius base, timer, rate, area probe): None is random. Every branch of
# the arc part's step, in 25 calls (the probe, the kill and the sound are recorders: they note what they were given)
ARC_CASES = [(0, 0, 1, 1.0, -5.0, None, None, None, 0, 3, 0), (0, 0, 0, 1.0, -5.0, None, None, None, 0, 3, 0),
             (0, 0, 1, 1.0, 5.0, None, None, None, 0, 3, 0), (1, 0, 0, 1.0, 1.0, 1.0, None, None, 0, 0, 0),
             (1, 0, 0, 1.0, 1.0, 3.0, None, None, 0, 0, 0), (1, 1, 0, 1.0, 1.0, 3.0, None, None, 400, 0, 0),
             (1, 1, 0, 1.0, 1.0, 3.0, None, None, 100, 0, 0), (1, 2, 1, 1.0, 1.0, 3.0, None, None, 0, 0, 0),
             (1, 2, 0, 1.0, 1.0, 3.0, None, None, 0, 0, 0), (1, 3, 0, 1.0, 1.0, 3.0, None, None, 0, 0, 0),
             (2, 0, 0, 1.0, 1.0, None, 0.5, None, 0, 3, 0), (2, 0, 0, 1.0, 1.0, None, 0.05, None, 0, 3, 0),
             (2, 1, 0, 1.0, 1.0, None, None, -0.1, 0, 3, 0), (2, 1, 0, 1.0, 1.0, None, None, 0.5, 0, 3, 0),
             (2, 2, 0, 35.0, 1.0, None, None, None, 0, 3, 0), (2, 2, 0, 1.0, -45.0, None, None, None, 0, 3, 0),
             (2, 2, 0, 1.0, 1.0, None, None, 0.5, 0, 5, 1), (2, 2, 0, 1.0, 1.0, None, None, -1.0, 0, -5, 0),
             (2, 2, 0, 1.0, 1.0, None, None, 1.0, 0, 0, 0), (2, 3, 0, 1.0, 1.0, None, None, None, 0, 3, 0),
             (3, 0, 0, 1.0, 1.0, None, None, None, 0, 3, 0),
             (2, 0, 0, 1.0, 1.0, None, 0.0, 0.2, 0, 3, 0),
             (1, 0, 0, 1.0, 1.0, -1.0, None, None, 0, 0, 0), (0, 0, 1, 1.0, 0.0, None, None, None, 0, 3, 0),
             (1, 0, 0, 1.0, 1.0, 2.0, None, None, 0, 0, 0)]
_ACASE = [0]


def arc_part_step(t):
    f = t.rng.uniform
    kind, st, culled, px, py, cy, cz, rad, timer, rate, area = ARC_CASES[_ACASE[0] % len(ARC_CASES)]
    _ACASE[0] += 1
    room = bytearray(t.rng.getrandbits(8) for _ in range(0x30))
    room[0] = kind
    struct.pack_into('<H', room, 2, timer)
    struct.pack_into('<3f', room, 4, f(-30, 30), f(-3, 3) if cy is None else cy, f(-1, 1) if cz is None else cz)
    struct.pack_into('<f', room, 0x10, f(-1, 1) if rad is None else rad)
    struct.pack_into('<i', room, 0x18, t.rng.randint(-0x8000, 0x8000))
    struct.pack_into('<i', room, 0x1C, t.rng.randint(-0x8000, 0x8000))
    struct.pack_into('<h', room, 0x20, rate)
    struct.pack_into('<f', room, 0x28, f(-0.5, 0.5))
    struct.pack_into('<f', room, 0x2C, f(-0.5, 0.5))
    b = bytearray(t.rng.getrandbits(8) for _ in range(0x7C))
    b[0] = culled
    b[0x68] = st
    struct.pack_into('<3f', b, 4, px, py, f(-3, 3))
    struct.pack_into('<3f', b, 0x10, f(-3, 3), f(-3, 3), f(-3, 3))
    struct.pack_into('<I', b, 0x78, t.bytes(bytes(room)))
    c = _Base(t)
    c.replace(_a('area_probe'), 'p', ret=area, tag=1)
    c.replace(_a('kill_burst'), 'fippi', tag=2)
    c.replace(_a('snd_shot_play'), 'pi', tag=3)
    t.ret = 'r0'
    return [t.bytes(bytes(0x18) + bytes(b)) + 0x18]
