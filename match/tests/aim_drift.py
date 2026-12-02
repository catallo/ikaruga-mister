"""tests for match/src/aim_drift.c (tools/difftest.py; match/GUIDE.md says how they are written). A family C part's work
(0x78 bytes) with its 8-byte extra at +0x74 is built here, in each of the states, with the aim and the culled byte chosen
by the call. aim_angle (the ship's angle, read from the game's ship) is a recorder answering the aim the test chose; the
angle difference, the polar point and the rest run as the game's code."""
import struct

from model import _Calls

AIM_ANGLE = 0x8C094550
SIGS = {'aim_angle': 'ip>i'}
_CALLS = [0]

# the cases in turn (k % 14): state 0 ends or not, state 1 turns (the aim on either side of the angle) or ends, state 2 is
# culled, or drifts with its speed under or over 1 (and the speed bump at 0.99)
_CASES = [
    (0, 16, 0, 0.0, 0), (0, 3, 0, 0.0, 0),
    (1, 16, 0, 0.0, 1), (1, 16, 0, 0.0, -1), (1, 17, 0, 0.0, 1), (1, 5, 0, 0.0, -1),
    (2, 0, 1, 0.5, 0), (2, 0, 0, 0.5, 0), (2, 0, 0, 0.99, 0), (2, 0, 0, 1.0, 0), (2, 0, 0, 1.5, 0),
    (3, 0, 0, 0.0, 0), (4, 0, 0, 0.0, 0), (1, 16, 0, 0.0, 0), (2, 0, 0, 0.0, 0),
]


def _next():
    """which of the 25 calls this is (0 to 24, in order)"""
    _CALLS[0] += 1
    return (_CALLS[0] - 1) % 25


def aim_drift_step(t):
    t.ret = 'r0'
    k = _next()
    st, counter, culled, speed, side = _CASES[k % len(_CASES)]
    b = bytearray(t.rng.getrandbits(8) for _ in range(0x78))
    b[0] = culled
    struct.pack_into('<3f', b, 4, t.rng.uniform(-20, 20), t.rng.uniform(-20, 20), 0.0)
    struct.pack_into('<3f', b, 0x10, t.rng.uniform(-1, 1), t.rng.uniform(-1, 1), 0.0)
    rot = t.rng.randint(-0x7000, 0x7000)
    struct.pack_into('<i', b, 0x20, rot)
    b[0x68] = st
    b[0x69] = 1
    b[0x6A] = 0
    struct.pack_into('<f', b, 0x6C, t.rng.uniform(-1, 1))
    ex = bytearray(8)
    struct.pack_into('<H', ex, 0, counter)
    struct.pack_into('<f', ex, 4, speed)
    struct.pack_into('<I', b, 0x74, t.bytes(bytes(ex)))
    # the aim: on either side of the angle (or its near values), as the difference's sign and size need
    aim = (rot + side * t.rng.randint(0x100, 0x3000)) & 0xFFFF
    c = _Calls(t)
    c.replace(AIM_ANGLE, 'ip>i', ret=aim)
    return [t.bytes(bytes(b))]
