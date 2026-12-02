"""tests for match/src/swing.c (tools/difftest.py; match/GUIDE.md says how they are written). The swing's place is made
here: up or down, and near the end it turns at, or short of it, so both ways of each test run in the 25 calls."""
import struct

_CALLS = [0]


def _next():
    """the call's number, 0 to 24 over the 25 calls"""
    _CALLS[0] += 1
    return (_CALLS[0] - 1) % 25


def swing_step(t):
    t.ret = None
    k = _next()
    d = k % 2
    if d == 0:                                      # going down: turns below -4.75
        y = t.rng.uniform(-11.9, -4.8) if k % 4 == 0 else t.rng.uniform(-4.7, 12.0)
        if k % 8 == 2:                              # exactly -4.75: the step lands on -11.5, which does not turn
            y = -4.75
    else:                                           # going up: turns above 4.75
        y = t.rng.uniform(4.8, 11.9) if k % 4 == 1 else t.rng.uniform(-12.0, 4.7)
        if k % 8 == 3:                              # exactly 4.75: the step lands on 11.5, which does not turn
            y = 4.75
    w = bytearray(t.rng.getrandbits(8) for _ in range(0x18))
    struct.pack_into('<f', w, 4, y)
    w[0x14] = d
    return [t.bytes(bytes(w))]
