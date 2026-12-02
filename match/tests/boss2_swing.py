"""tests for match/src/boss2_swing.c (tools/difftest.py; match/GUIDE.md says how they are written). The swinging piece's
update, init and maker run deep (njSin is the game's); the part_a_make the maker calls is a recorder that gives back a
piece whose track (at its +0x78) the test has set up."""
import struct

from model import _Calls
from common import ARENA

PART_A_MAKE = 0x8C093ED4
SIGS = {'part_a_make': 'pi>p'}
_CALLS = [0]


def _next():
    """which of the 25 calls this is"""
    _CALLS[0] += 1
    return _CALLS[0] % 25


def _piece(t, x, y, z, culled, track):
    """a swinging piece's work (PartA: its 0x18-byte header before it, its track pointer at +0x78); returns the work"""
    b = bytearray(t.rng.getrandbits(8) for _ in range(0x18 + 0x7C + 8))
    o = 0x18
    b[o] = culled
    struct.pack_into('<3f', b, o + 4, x, y, z)
    struct.pack_into('<3f', b, o + 0x10, *[t.rng.uniform(-1, 1) for _ in range(3)])
    struct.pack_into('<I', b, o + 0x78, track)
    base = t.bytes(bytes(b))
    return base + o


def _track(t, cx, radius, fall, angle, spin, clock):
    """a swing's track block (cx, radius, fall as floats; angle, spin, clock as integers)"""
    return t.bytes(struct.pack('<3f3i', cx, radius, fall, angle, spin, clock))


def boss2_swing_update(t):
    t.ret = None
    k = _next() - 1
    cx = t.rng.uniform(-30, 30)
    radius = t.rng.uniform(0.5, 4.0)
    if k % 4 < 2:
        y, fall = -50.0, 0.0
    else:
        y, fall = (0.0 if k % 4 == 2 else -37.5), (t.rng.uniform(-0.5, 0.5) if k % 4 == 2 else 0.0)
    clock, spin = (0x7F00, 0x200) if k % 3 == 0 else (0x100, t.rng.randint(0, 0x7F))
    tr = _track(t, cx, radius, fall, t.rng.randint(-0x7FFF, 0x7FFF), spin, clock)
    return [_piece(t, t.rng.uniform(-30, 30), y, t.rng.uniform(-3, 3), 0 if k % 4 == 1 else 1, tr)]


def boss2_swing_init(t):
    t.ret = None
    k = _next() - 1
    tr = t.buf(0x18)
    spec = bytearray(t.rng.getrandbits(8) for _ in range(0x40))
    struct.pack_into('<3f', spec, 0x18, t.rng.uniform(-30, 30), t.rng.uniform(1, 4), t.rng.uniform(-0.5, 0.5))
    spec[0x39] = t.rng.getrandbits(8)
    spec[0x3A] = t.rng.getrandbits(8)
    w = _piece(t, t.rng.uniform(-30, 30), t.rng.uniform(-30, 30), t.rng.uniform(-3, 3), k % 2, tr)
    return [w, t.bytes(bytes(spec))]


def boss2_swing_make(t):
    t.ret = 'r0'
    k = _next() - 1
    tr = t.buf(0x18)
    piece = _piece(t, 0.0, 0.0, 0.0, 0, tr)
    c = _Calls(t)
    c.replace(PART_A_MAKE, 'pi>p', ret=0 if k % 6 == 5 else piece)
    spec = bytearray(t.rng.getrandbits(8) for _ in range(0x40))
    struct.pack_into('<3f', spec, 0x18, t.rng.uniform(-30, 30), t.rng.uniform(1, 4), t.rng.uniform(-0.5, 0.5))
    spec[0x39] = t.rng.getrandbits(8)
    spec[0x3A] = t.rng.getrandbits(8)
    return [t.bytes(bytes(spec))]
