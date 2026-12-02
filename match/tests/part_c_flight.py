"""tests for match/src/part_c_flight.c (tools/difftest.py; match/GUIDE.md says how they are written). The step calls
nothing: the part is a family C part (its work after the task header), its extra room a FlyExtra. Over the 25 calls the
state is 0 (the float a1c above or below the part's y), 1 (the kind byte 0 or not; culled or not, so the return of 1
is taken), 2 and 3 (past the flight); the turn goes both ways past its clamp, and the y speed both ways of -0.1."""
import struct

from common import ARENA

_CALLS = [0]


def _next():
    """the call's number, 0 to 24 over the 25 calls"""
    _CALLS[0] += 1
    return (_CALLS[0] - 1) % 25


def part_c_flight_step(t):
    k = _next()
    rng = t.rng
    extra = bytearray(12)
    struct.pack_into('<B', extra, 0, k % 3)                  # the kind: 0, 1, 2
    struct.pack_into('<f', extra, 4, rng.uniform(-80, 80))   # a1c: compared with the part's y
    struct.pack_into('<f', extra, 8, rng.uniform(0, 1))      # the speed (not read by the step)
    e = t.bytes(bytes(extra))
    w = bytearray(rng.getrandbits(8) for _ in range(0x78))
    struct.pack_into('<B', w, 0x00, 1 if (k // 4) % 2 else 0)                 # culled
    struct.pack_into('<3f', w, 0x04, rng.uniform(-50, 50), rng.uniform(-80, 80), rng.uniform(-50, 50))
    struct.pack_into('<3f', w, 0x10, rng.uniform(-0.3, 0.3), rng.uniform(-1, 1), rng.uniform(-0.3, 0.3))
    turn = rng.randrange(-0x30000, 0x30000)                                    # rot_z
    if k % 4 == 1:                                    # state 1: turns past the clamp, one way or the other
        turn = (1 if (k // 4) % 2 == 0 else -1) * rng.randrange(0x22000, 0x30000)
    struct.pack_into('<i', w, 0x24, turn)
    w[0x68] = k % 4                                                            # state
    struct.pack_into('<I', w, 0x74, e)                                         # extra
    a = t.bytes(bytes(0x18) + bytes(w)) + 0x18
    t.ret = 'r0'
    return [a]
