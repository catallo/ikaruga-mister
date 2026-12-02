"""tests for match/src/sd_a_arm7.c (tools/difftest.py; match/GUIDE.md says how they are written).

sdArm7ResetKeep and sdArm7ResetRel read the AICA's control register with Sega's word copy (FUN_8c02b094) and write
it back with the other (FUN_8c02b450). Both copies are recorders (_Calls): the read gives the test's register value,
the write is noted with the word written. The interrupt mask calls are the game's own (get_imask, set_imask)."""
from model import _Calls

M = 0xFFFFFFFF
COPY_IN = 0x8C02B094                # FUN_8c02b094(src, dst, size, count, src_mode, dst_mode): the AICA register to memory
COPY_OUT = 0x8C02B450               # FUN_8c02b450: memory to the AICA register, the same arguments

SIGS = {}
UNREACHED = {}


def _copies(t, value):
    """the two copies, the read giving value (the register as the test sets it)"""
    c = _Calls(t)
    c.replace(COPY_IN, 'p-iiii', 0, 1, put=((1, [value]),))
    c.replace(COPY_OUT, '-piiii', 0, 2, mem=((0, 1, 0, 0),))
    return c


def sdArm7ResetKeep(t):
    t.ret = 'r0'
    _copies(t, t.u32(0, M))
    return []


def sdArm7ResetRel(t):
    t.ret = 'r0'
    _copies(t, t.u32(0, M))
    return []
