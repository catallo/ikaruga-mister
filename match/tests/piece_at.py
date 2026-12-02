"""tests for match/src/piece_at.c (tools/difftest.py; match/GUIDE.md says how they are written). The owner's work has the
spawn point at +0x18 and +0x1C (floats). ring_piece_task_make runs as the game's (its task made deep), part_make is a
recorder (its arguments noted); the piece's step is not run (only its address stored)."""
import struct

from model import _Calls

PART_MAKE = 0x8C093C3C


def piece_at_make(t):
    """a ring piece made at a random point (its owner's work with the floats at +0x18 and +0x1C): the task made deep (the
    last five runs have no memory for it), the part recorded"""
    t.ret = 'r0'
    _Calls(t).replace(PART_MAKE, 'ppiii', tag=1)
    b = bytearray(t.rng.getrandbits(8) for _ in range(0x40))
    struct.pack_into('<ff', b, 0x18, t.rng.uniform(-30, 30), t.rng.uniform(-40, 40))
    return [t.bytes(bytes(b))]
