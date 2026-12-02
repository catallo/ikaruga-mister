"""tests for match/src/boss_start.c (tools/difftest.py; match/GUIDE.md says how they are written). task_create is a
recorder that notes its arguments and answers a made work (0x2C bytes of junk) or 0; boss_side_make is a recorder; the
random bits (rand16) run deep."""
from model import _Calls

TASK_CREATE = 0x8C079314
BOSS_SIDE_MAKE = 0x8C0AD5C4
_CALLS = [0]


def _next():
    """the call's number, 0 to 24 over the 25 calls"""
    _CALLS[0] += 1
    return (_CALLS[0] - 1) % 25


def boss_side_start(t):
    t.ret = None
    k = _next()
    made = t.bytes(bytes(t.rng.getrandbits(8) for _ in range(0x18 + 0x2C))) + 0x18 if k % 2 else 0
    c = _Calls(t)
    c.replace(TASK_CREATE, 'ppii', made, tag=1)
    c.replace(BOSS_SIDE_MAKE, 'i', 0, tag=2)
    return [t.u32(0, 0xFFFF)]
