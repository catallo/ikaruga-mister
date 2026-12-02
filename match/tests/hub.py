"""tests for match/src/hub.c (tools/difftest.py; match/GUIDE.md says how they are written). The owner is built here
(its base angle at +0x20); the hub's task (task_create) is a recorder that hands back the work it is given, or 0 on
some calls (the no-memory path); the recorder notes the task's routines, size and list."""
import struct

from model import _Calls
from common import ARENA

TASK_CREATE = 0x8C079314
_CALLS = [0]


def _next():
    """which of the 25 calls this is"""
    _CALLS[0] += 1
    return _CALLS[0] % 25


def hub_make(t):
    t.ret = None
    k = _next() - 1
    arm = t.buf(0x60)                                          # the hub's work, made by task_create
    c = _Calls(t)
    c.replace(TASK_CREATE, 'ppii>p', ret=0 if k % 6 == 5 else arm)
    b = bytearray(t.rng.getrandbits(8) for _ in range(0x60))
    struct.pack_into('<i', b, 0x20, t.rng.randint(-0x8000, 0x7FFF))   # the owner's base angle
    owner = t.bytes(bytes(b))
    return [owner, t.rng.randint(-0x80000000, 0x7FFFFFFF), (k % 2) ^ 1]
