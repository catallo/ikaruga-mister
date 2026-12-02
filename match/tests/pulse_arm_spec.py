"""tests for match/src/pulse_arm_spec.c (tools/difftest.py; match/GUIDE.md says how they are written). The spec's speed x
(positive, negative, zero), its timer, side and step are chosen by the call. pulse_arm_make runs for real; its task and
part are recorders (the task's work is a buffer with room for the arm and its extra)."""
import struct

from model import _Calls

TASK_CREATE = 0x8C079314
PART_MAKE = 0x8C093C3C
SIGS = {'task_create': 'ppii>p', 'part_make': 'ppipp'}
_CALLS = [0]


def _next():
    """which of the 25 calls this is (0 to 24, in order)"""
    _CALLS[0] += 1
    return (_CALLS[0] - 1) % 25


def pulse_arm_spec_make(t):
    k = _next()
    spec = bytearray(t.rng.getrandbits(8) for _ in range(0x40))
    struct.pack_into('<f', spec, 0x18, (0.5, -0.5, 0.0)[k % 3] * t.rng.uniform(0.5, 2.0))
    struct.pack_into('<f', spec, 0x1C, t.rng.uniform(-3, 3))
    spec[0x39] = (1, 3, 0, 200)[k % 4]
    spec[0x3A] = (0, 1)[(k // 2) % 2]
    arm = t.buf(0x18 + 0x13C + 0x18)                 # the task header, the arm and its extra
    c = _Calls(t)
    c.replace(TASK_CREATE, 'ppii>p', ret=0 if k % 5 == 4 else arm + 0x18)
    c.replace(PART_MAKE, 'ppipp', tag=2, mem=[(1, 16, 0, 4)])
    t.ret = 'r0'
    return [t.bytes(bytes(spec))]
