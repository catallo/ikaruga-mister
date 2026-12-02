"""tests for match/src/spin_piece.c (tools/difftest.py; match/GUIDE.md says how they are written). The piece's work is a
task's work (its header before it), with its spin word in the extra room and the pointer to it at +0xF0. piece_move is
the game's own code and runs deep. The stage setting (DAT_8c174e18) is 0 on some calls and 1 or 2 on others, so both
the whole spin and the half are taken."""
import struct

from common import ARENA

STAGE_SETTING = 0x8C174E18              # DAT_8c174e18
_CALLS = [0]


def _next():
    """the call's number, 0 to 24 over the 25 calls"""
    _CALLS[0] += 1
    return (_CALLS[0] - 1) % 25


def spin_piece_update(t):
    k = _next()
    rng = t.rng
    t.poke8(STAGE_SETTING, 0 if k % 2 == 0 else 1 + k % 2)
    w = bytearray(rng.getrandbits(8) for _ in range(0x100))
    struct.pack_into('<3f', w, 0x04, rng.uniform(-20, 20), rng.uniform(-60, 60), rng.uniform(-20, 20))
    struct.pack_into('<3f', w, 0x10, rng.uniform(-1, 1), rng.uniform(-1, 1), rng.uniform(-1, 1))
    struct.pack_into('<i', w, 0x20, rng.randrange(-0x10000, 0x10000))
    struct.pack_into('<i', w, 0xF4, rng.randrange(-0x2000, 0x2000))
    a = t.bytes(bytes(0x18) + bytes(w)) + 0x18
    struct.pack_into('<I', t.mem, a - ARENA + 0xF0, a + 0xF4)
    t.ret = 'r0'
    return [a]
