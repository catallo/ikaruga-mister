"""tests for match/src/turn_drop_emit.c (tools/difftest.py; match/GUIDE.md says how they are written). part_c_make is a
recorder (it notes the record and answers a made work, or 0); the drop's step and the task's end are the game's own
or recorders: task_end is a recorder, so the emitter's end is noted, not run."""
import struct

from model import _Calls


def _a(name):
    from main import _addr
    return _addr(name)


def _made(t):
    """a made family C work: its header (0x18) and 0x78 bytes of junk"""
    b = bytearray(t.rng.getrandbits(8) for _ in range(0x18 + 0x78))
    return t.bytes(bytes(b)) + 0x18


def turn_drop_make(t):
    """a record: its place and velocity (the velocity words read), made or not"""
    made = _made(t) if t.u32(0, 1) else 0
    rec = bytearray(t.rng.getrandbits(8) for _ in range(0x3C))
    f = t.rng.uniform
    struct.pack_into('<6f', rec, 0x0, *[f(-40, 40) for _ in range(3)], *[f(-2, 2) for _ in range(3)])
    c = _Calls(t)
    c.replace(_a('part_c_make'), 'pi', ret=made, tag=1, mem=[(0, 9, 0, 4)])
    t.ret = 'r0'
    return [t.bytes(bytes(rec)) + 0]


# (count, cycle, frame) states: the frame at 20 is the one that ends it; cycle 6 flips the side
_STATES = [(5, 0, 3), (16, 0, 3), (16, 2, 20), (16, 4, 9), (16, 6, 9), (16, 1, 0), (16, 3, 20), (3, 6, 9),
           (16, 2, 3), (255, 0, 0)]


def turn_drop_emit_step(t):
    """the emitter: a count that is or is not 16, the cycle in its group, the frame count near its end"""
    n = t.u32(0, 24)
    count, cycle, frame = _STATES[n % len(_STATES)]
    w = bytearray(t.rng.getrandbits(8) for _ in range(0x4C))
    struct.pack_into('<HH', w, 0, frame, count)
    w[4] = t.rng.getrandbits(1)
    w[5] = cycle
    struct.pack_into('<f', w, 8, 20.0)
    struct.pack_into('<f', w, 0x0C, t.rng.uniform(-40, 40))
    c = _Calls(t)
    c.replace(_a('part_c_make'), 'pi', ret=_made(t), tag=1, mem=[(0, 9, 0, 4)])
    c.replace(_a('task_end'), 'p', 0, tag=2)
    t.ret = None
    return [t.bytes(bytes(0x18) + bytes(w)) + 0x18]


def turn_drop_emit_make(t):
    """the emitter's task: made (or not, when there is no room, by the game's own allocator)"""
    t.ret = 'r0'
    return []
