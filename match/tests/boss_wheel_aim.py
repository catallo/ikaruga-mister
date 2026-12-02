"""tests for match/src/boss_wheel_aim.c (tools/difftest.py; match/GUIDE.md says how they are written). The wheel's work
(0x7BC bytes: its core at +0, its shot rotation at +0x10, the shots made at +0x14, its counter at +0x28) and the core (its
angle at +0x20) are built here; the shots (wheel_aim_make) are a recorder: noted with their arguments. The 25 calls are the
25 cases listed: the core's angle either side of 0x9000, the shot counts at and about each limit and each ring's shot,
every rotation, the counter a multiple of 36 or not, and the setting (8C174E18) 0 or not."""
import struct

from model import _Calls

SETTING, AIM_MAKE = 0x8C174E18, 0x8C0BBCD8
SIGS = {}
_CALLS = [0]
# (core angle, shots made, rotation, counter, setting)
CASES = [
    (0x1000, 0, 0, 0, 0), (0x1000, 0, 0, 36, 1), (-0x2000, 5, 2, 72, 2), (0x8FFF, 0x32, 3, 36, 1),
    (0x8FFF, 0x33, 3, 36, 1), (0x2345, 0x0F, 5, 36, 0), (0x2345, 0x0F, 4, 36, 1), (0x2345, 0x23, 1, 108, 1),
    (0x2345, 0x23, 3, 36, 0), (0x2345, 0x10, 3, 35, 1), (0x2345, 4, 0, 37, 1), (0, 0x11, 2, 1, 0),
    (0x9000, 0, 0, 0, 0), (0x9000, 0x65, 2, 36, 1), (0x9000, 0x66, 2, 36, 1), (0x9000, 0x42, 3, 36, 1),
    (0x9000, 0x42, 5, 36, 0), (0x9800, 0x56, 2, 72, 1), (0x7FFFFFFF, 0x56, 6, 36, 0), (0xA000, 0x20, 1, 35, 1),
    (0xA000, 0x20, 4, 36, 2), (0xA000, 0x43, 0, 36, 1), (0xB000, 0x67, 1, 36, 1), (0xC000, 0x57, 3, 144, 0),
    (0xC000, 0x44, 3, 36, 1),
]


def boss_wheel_aim(t):
    t.ret = None
    _Calls(t).replace(AIM_MAKE, 'fcpiih')            # the shots: a recorder that notes each one
    n = _CALLS[0] % len(CASES)
    _CALLS[0] += 1
    angle, shots, rot, wait, setting = CASES[n]
    b = bytearray(t.rng.getrandbits(8) for _ in range(0x380))
    struct.pack_into('<i', b, 0x20, angle)
    t.bytes(bytes(0x18))
    core = t.bytes(bytes(b))
    w = bytearray(t.rng.getrandbits(8) for _ in range(0x7BC))
    struct.pack_into('<I', w, 0, core)
    struct.pack_into('<H', w, 0x10, rot)
    struct.pack_into('<H', w, 0x14, shots)
    struct.pack_into('<H', w, 0x28, wait)
    t.poke8(SETTING, setting)
    t.bytes(bytes(0x18))
    return [t.bytes(bytes(w))]
