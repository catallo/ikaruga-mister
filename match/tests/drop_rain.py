"""tests for match/src/drop_rain.c (tools/difftest.py; match/GUIDE.md says how they are written). drop_fall (a drop)
and task_create and task_end are recorders (drop_fall notes the place it is given; the task maker answers a work or
0); rand16, the sway's reflections and the watch count run as the game has them (watch_count is a recorder: the
watch slot's answer is the test's)."""
import struct

from model import _Calls

_CALLS = [0]
DROP_FALL = 0x8C0ADE54
TASK_CREATE = 0x8C079314
TASK_END = 0x8C079474
WATCH_COUNT = 0x8C09092C
DROP_RAIN_UPDATE = 0x8C0ADE70
RAND_SEED = 0x8C174E90              # rand16's state (rand.c)


def _parent(t):
    """a parent task's work (its header, 0x18 bytes, with the dying byte set or not)"""
    h = bytearray(t.rng.getrandbits(8) for _ in range(0x18 + 0x20))
    h[1] = t.rng.choice((0, 1))
    return t.bytes(bytes(h)) + 0x18


def drop_rain_update(t):
    c = _Calls(t)
    rng = t.rng
    f = rng.uniform
    _CALLS[0] += 1
    # the flip at random: rand16 is the seed + 1 mod 4 (rand.c), so a seed 3 mod 4 flips
    mode = _CALLS[0] % 4       # 0: the sway at -13.5 going down, 1: at 13.5 going up (the reflections), 2, 3: at random
    t.poke32(RAND_SEED, (rng.getrandbits(32) & ~3) | (3 if mode == 2 else rng.choice((3, 0, 1, 2)) if mode == 3 else 0))
    w = bytearray(rng.getrandbits(8) for _ in range(0x50))
    parent = _parent(t) if rng.random() < 0.8 else 0
    struct.pack_into('<I', w, 0, parent)
    w[4] = rng.choice((0, 1))                        # the parent has ended
    w[5] = rng.choice((0, 1))                        # the sway's direction
    period = rng.choice((12, 12, 12, 5))
    struct.pack_into('<HH', w, 6, rng.choice((period, period, 0, 3, 11)), period)
    struct.pack_into('<H', w, 0xA, rng.choice((0, 1, 2, 5, 6, 17, 18, 19, 22, 23, 24, 26, 30, 47, rng.randrange(60))))
    struct.pack_into('<f', w, 0xC, rng.choice((20.0, -20.0, 14.0, -14.0, 13.5, -13.5, 0.0, f(-22, 22), f(-22, 22))))
    if mode < 2:                                 # the edges: a sway that reaches the reflection in one step
        struct.pack_into('<f', w, 0xC, -13.5 if mode == 0 else 13.5)
        w[5] = 1 if mode == 0 else 0
        struct.pack_into('<HH', w, 6, period, period)
        struct.pack_into('<H', w, 0xA, 0)
    if mode == 2:                                # a drop due, and the flip (the seed 3 mod 4)
        struct.pack_into('<HH', w, 6, period, period)
        struct.pack_into('<H', w, 0xA, 0)
    struct.pack_into('<3f', w, 0x10, f(-40, 40), f(-40, 40), f(-5, 5))
    c.replace(DROP_FALL, 'p', 0, mem=[(0, 3, 0, 4)])
    c.replace(TASK_END, 'p', 0)
    c.replace(WATCH_COUNT, 'i', 0)
    t.ret = None
    return [t.bytes(bytes(w)) + 0]


def drop_rain_make(t):
    c = _Calls(t)
    made = t.buf(0x50) if t.u32(0, 3) else 0
    c.replace(TASK_CREATE, 'ppii', made)
    t.ret = 'r0'
    return [_parent(t)]


def drop_seq_update(t):
    c = _Calls(t)
    rng = t.rng
    _CALLS[0] += 1
    st = (0, 0, 1, 1, 2, 2, 3, 4)[_CALLS[0] % 8]
    w = bytearray(rng.getrandbits(8) for _ in range(4))
    w[0] = st
    w[1] = rng.choice((1, 1, 0, 2, 30))
    struct.pack_into('<H', w, 2, rng.choice((0, 5, 0x47E, 0x47F, 0x480, 0x1000, 0xFFFF)))
    c.replace(WATCH_COUNT, 'i', rng.choice((0, 1, 2)))
    c.replace(0x8C0ADF98, 'p', 0)
    t.ret = None
    return [t.bytes(bytes(w))]


def drop_seq_make(t):
    """a stage event's routine: makes a rain sequence. task_create (a recorder) answers a made work of 4 after its
    header, or 0; the work's state and frames are set to 0 as the game sets them. The record's argument is not used."""
    made = 0
    if t.u32(0, 1):
        made = t.bytes(bytes(t.rng.getrandbits(8) for _ in range(0x18 + 4))) + 0x18
    c = _Calls(t)
    c.replace(TASK_CREATE, 'ppii', ret=made, tag=1)
    t.ret = 'r0'
    return [t.u32(0, 0xFFFFFFFF)]
