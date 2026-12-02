"""tests for match/src/rank_timeout.c (tools/difftest.py; match/GUIDE.md says how they are written). The work (4 bytes, the
task header before it) holds the state, the count and the timer; the pads are Pad blobs (0x34 bytes, pressed at +0x10)
where pad1_q points. task_end runs as the game's; task_create is a recorder that returns the work or nothing."""
import struct

from common import ARENA
from model import _Calls

PADS = 0x8C174D70                   # pad1_q: two Pad pointers
TASK_CREATE = 0x8C079314
SIGS = {}
_CALLS = {}


def _next(name):
    """which of the 25 calls of this routine's test this is, counted per routine"""
    _CALLS[name] = _CALLS.get(name, 0) + 1
    return _CALLS[name] % 25


def _pads(t, pressed0, pressed1):
    """the two pads (0x34 bytes each), pressed (+0x10) as given, where pad1_q points"""
    for i, v in enumerate((pressed0, pressed1)):
        a = t.buf(0x34)
        struct.pack_into('<I', t.mem, a - ARENA + 0x10, v)
        t.poke32(PADS + 4 * i, a)


def _work(t, state, count, timer):
    """the work (4 bytes) with the task's header (0x18 bytes) before it"""
    t.bytes(bytes(0x18))
    b = bytearray(4)
    b[0] = state
    b[1] = count
    struct.pack_into('<H', b, 2, timer)
    return t.bytes(bytes(b))


def rank_timeout_update(t):
    """state 0 with the timer just under, at and over 0xE10 (and one call with the timer as it is) and the pads pressed
    or not (calls 1 and 2: the mask's lowest bit alone, on each pad); state 1 with the count below 16 (the task ends) or
    from 16 up (it counts down); one call in 25 a state past 1 (nothing done)"""
    n = _next('rank_timeout_update')
    t.ret = None
    if n in (1, 2):                 # the lowest bit of the mask alone, on pad 1 then pad 2, at the timer's start
        _pads(t, 0x1 if n == 1 else 0, 0x1 if n == 2 else 0)
        return [_work(t, 0, 3, 0)]
    if n == 0:                      # a state past 1: nothing is done
        _pads(t, 0x10, 0)
        return [_work(t, t.rng.randint(2, 255), 7, 0x123)]
    if n % 3 == 2:
        count = (15, 16, 0, 255, 17, 31)[(n // 3) % 6]
        _pads(t, 0, 0)
        return [_work(t, 1, count, t.rng.randint(0, 0xFFFF))]
    timer = t.rng.choice((0, 0xE0E, 0xE0F, 0xE10, 0xFFFF, t.rng.randint(0, 0xFFFF)))
    pressed = t.rng.choice((0, 0, 0x1, 0x10, 0x3070F, 0x20000, 0x80000000))
    _pads(t, pressed if n % 2 else 0, 0 if n % 2 else pressed)
    return [_work(t, 0, t.rng.randint(0, 255), timer)]


def rank_timeout_make(t):
    """the task made (recorded; for one call in 5 the make gets nothing and writes nothing)"""
    n = _next('rank_timeout_make')
    _work_buf = t.buf(4)
    c = _Calls(t)
    c.replace(TASK_CREATE, 'ppii', ret=0 if n % 5 == 4 else _work_buf, tag=1)
    t.ret = None
    return []
