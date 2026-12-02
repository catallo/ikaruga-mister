"""tests for match/src/boss2_swing_ctl.c (tools/difftest.py; match/GUIDE.md says how they are written). The controller
runs deep: its shots (boss2_shot_make), its swings (boss2_swing_make), the watch slot, the players' count and its end
are recorders (the shots they give back are works with a header, whose task byte the test sets)."""
import struct

from model import _Calls
from common import ARENA

WATCH_COUNT = 0x8C09092C
SHOT_MAKE = 0x8C0AA244
SWING_MAKE = 0x8C0AAC5C
PLAYERS_DEC = 0x8C08260C
TASK_CREATE = 0x8C079314
TASK_END = 0x8C079474
SIGS = {'watch_count': 'i>i', 'boss2_shot_make': 'ph>p', 'boss2_swing_make': 'p>p', 'players_dec_26': '',
        'task_end': 'p', 'task_create': 'ppii>p'}
_CALLS = [0]


def _next():
    """which of the 25 calls this is"""
    _CALLS[0] += 1
    return _CALLS[0] % 25


# one row per call: (state, frame, count, left_a, left_b, shot A (1: set, 0: none), shot B, A's dying byte, B's, watch)
# every branch of the controller: state 0 (watch empty or not), state 1 (a shot ended: remade while its count and the
# frame allow, else cleared; both counts out moves on), state 2 (a batch at count 70; before and after frame 0x6D6),
# the frame's end at 0x73B, and a state no game code makes (3), which the routine passes over
CASES = [
    (0, 0x10, 0, 0, 0, 0, 0, 0, 0, 0), (0, 0x10, 0, 0, 0, 0, 0, 0, 0, 1),
    (1, 0x10, 0, 2, 2, 1, 1, 1, 1, 0), (1, 0x10, 0, 1, 1, 1, 1, 1, 1, 0),
    (1, 0x604, 0, 2, 2, 1, 1, 1, 1, 0), (1, 0x10, 0, 2, 0, 1, 0, 0, 0, 0),
    (1, 0x10, 0, 3, 0, 0, 1, 1, 1, 0), (1, 0x10, 0, 0, 0, 0, 0, 0, 0, 0),
    (2, 0x10, 70, 0, 0, 0, 0, 0, 0, 0), (2, 0x200, 3, 0, 0, 0, 0, 0, 0, 0),
    (2, 0x6D6, 70, 0, 0, 0, 0, 0, 0, 0), (2, 0x73B, 70, 0, 0, 0, 0, 0, 0, 0),
    (3, 0x10, 70, 0, 0, 0, 0, 0, 0, 0), (1, 0x603, 0, 1, 2, 1, 1, 1, 1, 0),
    (1, 0x10, 0, 2, 2, 1, 1, 0, 1, 0), (1, 0x10, 0, 2, 2, 1, 1, 1, 0, 0),
    (2, 0x10, 70, 0, 0, 0, 0, 0, 0, 0), (2, 0x603, 69, 0, 0, 0, 0, 0, 0, 0),
    (1, 0x10, 0, 0, 2, 0, 1, 0, 1, 0), (0, 0x900, 0, 0, 0, 0, 0, 0, 0, 0),
    (1, 0x10, 0, 1, 0, 1, 0, 1, 0, 0), (2, 0x10, 70, 0, 0, 0, 0, 0, 0, 0),
    (2, 0x10, 71, 0, 0, 0, 0, 0, 0, 0), (1, 0x10, 0, 0, 1, 0, 1, 1, 1, 0),
    (0, 0x73B, 0, 0, 0, 0, 0, 0, 0, 0),
]


def boss2_swing_ctl_update(t):
    t.ret = None
    k = _next() - 1
    state, frame, count, left_a, left_b, ptr_a, ptr_b, dy_a, dy_b, watch = CASES[k]
    shot_a = t.buf(0x40) + 0x18                     # the shots' works: their task headers before them
    shot_b = t.buf(0x40) + 0x18
    t.poke8(shot_a - 0x17, dy_a)                    # the shots' header bytes: 1 once a shot has ended
    t.poke8(shot_b - 0x17, dy_b)
    c = _Calls(t)
    c.replace(WATCH_COUNT, 'i>i', ret=watch)
    c.replace(SHOT_MAKE, 'ph>p', ret=shot_a)
    c.replace(SWING_MAKE, 'p>p', ret=0)
    c.replace(PLAYERS_DEC, '')
    c.replace(TASK_END, 'p')
    b = bytearray(t.rng.getrandbits(8) for _ in range(0x18 + 0xD8))
    o = 0x18
    b[o] = state
    b[o + 1] = t.rng.getrandbits(8)
    b[o + 2] = count
    struct.pack_into('<H', b, o + 4, frame)
    struct.pack_into('<2i', b, o + 0x48, left_a, left_b)
    struct.pack_into('<2I', b, o + 0x50, shot_a if ptr_a else 0, shot_b if ptr_b else 0)
    base = t.bytes(bytes(b))
    return [base + o]


def boss2_swing_ctl_make(t):
    t.ret = None
    k = _next() - 1
    arm = t.buf(0x18 + 0xD8) + 0x18
    c = _Calls(t)
    c.replace(TASK_CREATE, 'ppii>p', ret=0 if k % 6 == 5 else arm)
    return []
