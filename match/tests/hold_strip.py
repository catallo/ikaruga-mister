"""tests for match/src/hold_strip.c (tools/difftest.py; match/GUIDE.md says how they are written). The strip's task
is made by task_create, a recorder here: it notes its arguments and gives back the work it is given (a buffer), or 0
(no room) on every fifth call. The camera (DAT_8c1e7e90) is poked: its distance at +8."""
import struct

from model import _Calls

SIGS = {}
TASK_CREATE = 0x8C079314
CAMERA = 0x8C1E7E90
_CALLS = {}


def _next(name):
    """which of the 25 calls of this routine's test this is (so each case runs at least once)"""
    _CALLS[name] = _CALLS.get(name, 0) + 1
    return _CALLS[name] % 25


def hold_strip_make(t):
    """the strip: its colour 0 or not, its flags, its angle above or not above 0, and no room on every fifth call"""
    n = _next('hold_strip_make')
    cam = bytearray(t.rng.getrandbits(8) for _ in range(0xA0))
    struct.pack_into('<i', cam, 8, t.rng.randint(-900, 900))
    t.poke32(CAMERA, t.bytes(bytes(cam)))
    buf = t.buf(0x3C4 + 0x18)
    work = buf + 0x18
    ret = 0 if n % 5 == 0 else work
    _Calls(t).replace(TASK_CREATE, 'ppii', ret=ret, tag=1)
    a = t.f(-50, 50)
    colour = 0 if (n // 2) % 2 else t.rng.choice((1, 2, 0x80))
    flags = t.rng.getrandbits(8)
    angle = (t.rng.randint(1, 0x7FFF) if (n // 4) % 2 else -t.rng.randint(0, 0x7FFF)) & 0xFFFFFFFF
    return [a, colour, flags, t.floats(3), angle]
