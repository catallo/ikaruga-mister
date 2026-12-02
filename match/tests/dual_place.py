"""tests for match/src/dual_place.c (tools/difftest.py; match/GUIDE.md says how they are written)"""
import struct

_CALLS = [0]


def _next():
    """which of the 25 calls this is (so each case is run at least once, whatever the random numbers)"""
    _CALLS[0] += 1
    return _CALLS[0] % 25


def _pair(t, hold=(0, 0), progress=0):
    """a dual place (0xA8 bytes): the holds, the starts and goals (float and integer), the progress; junk elsewhere"""
    b = bytearray(t.rng.getrandbits(8) for _ in range(0xA8))
    b[0x10] = hold[0] & 0xFF
    b[0x11] = hold[1] & 0xFF
    struct.pack_into('<6f', b, 0x14, *[t.rng.uniform(-100, 100) for _ in range(6)])
    struct.pack_into('<6f', b, 0x2C, *[t.rng.uniform(-100, 100) for _ in range(6)])
    struct.pack_into('<6i', b, 0x44, *[t.rng.randint(-3000, 3000) for _ in range(6)])
    struct.pack_into('<6i', b, 0x5C, *[t.rng.randint(-3000, 3000) for _ in range(6)])
    struct.pack_into('<i', b, 0x74, progress)
    return t.bytes(bytes(b))


PROGRESS = (0, 0x1000, 0x4000, 0x7FFF, 0x8000, 0x8001, 0x9000, 0x3000, 0x6000)


def dual_place_one(t):
    t.ret = None
    k = _next() - 1
    hold = (-1 if k % 3 == 0 else 0, -1 if k % 4 == 0 else 0)
    if k % 5 == 2:
        hold = (0, 0)
    prog = PROGRESS[k % len(PROGRESS)]
    return [k % 2, _pair(t, hold=hold, progress=prog)]


def dual_place_all(t):
    t.ret = 'r0'
    k = _next() - 1
    holds = ((0, 0), (-1, 0), (0, -1), (-1, -1), (-128, 5))
    prog = PROGRESS[(k * 5) % len(PROGRESS)] if k % 4 else 0x8000
    return [_pair(t, hold=holds[k % len(holds)], progress=prog)]
