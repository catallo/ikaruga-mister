"""tests for match/src/area_burst.c (tools/difftest.py; match/GUIDE.md says how they are written). area_probe is a
recorder that answers 0 or 1 by the call; kill_burst and snd_shot_play are recorders too (their arguments noted, the
part's place and velocity read as words); the part's place and velocity are random."""
import struct

from common import ARENA
from model import _Calls as _Base

_CALLS = [0]


def _next():
    _CALLS[0] += 1
    return _CALLS[0] % 25


def _a(name):
    from main import _addr
    return _addr(name)


def area_burst_step(t):
    n = _next()
    c = _Base(t)
    c.replace(_a('area_probe'), 'p', ret=n % 2, tag=1)
    c.replace(_a('kill_burst'), 'fippi', ret=0, tag=2, mem=[(1, 3, 0, 4), (2, 3, 0, 4)])
    c.replace(_a('snd_shot_play'), 'pi', ret=0, tag=3, mem=[(0, 3, 0, 4)])
    f = t.rng.uniform
    w = bytearray(t.rng.getrandbits(8) for _ in range(0x18 + 0x7C))
    struct.pack_into('<3f', w, 4, f(-40, 40), f(-40, 40), f(-40, 40))
    struct.pack_into('<3f', w, 0x10, f(-3, 3), f(-3, 3), f(-3, 3))
    t.ret = 'r0'
    return [t.bytes(bytes(0x18) + bytes(w)) + 0x18]
