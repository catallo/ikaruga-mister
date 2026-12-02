"""tests for match/src/sd_b_memblk.c (tools/difftest.py; match/GUIDE.md says how they are written).

The library's state (sd_state, 8C12E430) is built as sd_memblk.py does (its handle table and count); the handles are
built in the test's memory. sdSysErrTrap is a recorder, and the CPU transfer (8C0618B8) is a recorder too (it copies
to the sound memory, which the test does not have): it notes its arguments and returns what the test chooses. The
memory block routines the destroy calls (check, state) run as the game's code."""
import struct

from common import ARENA
from model import _Calls

M = 0xFFFFFFFF
STATE = 0x8C12E430
SYS_ERR = 0x8C064510
TRANSFER = 0x8C0618B8
ENDH = 0x8C05F234
MAGIC, FREED = 0x4B4C424D, 0x6B6C626D
COUNTS = {}

UNREACHED = {
    'sdMemBlkDestroy': 'the wait loop 8C05EF34 to 8C05EF42 (for a busy block) is never entered: its test tst r5,r5 is on r5, '
                       'which the delay slot of the branch before it zeroes, so the branch always skips it',
}

SIGS = {'FUN_8c0618b8': 'piipp>i'}


def _k(name, n=25):
    """the number of this call of the routine's test, modulo n"""
    c = COUNTS.get(name, 0)
    COUNTS[name] = c + 1
    return c % n


def _trap(t):
    c = _Calls(t)
    c.replace(SYS_ERR, '-i', 0, 1)
    return c


def _state(t, use=0, missing=False):
    """the library's state: its count at +0x54 (the rest junk); sd_state is 0 when missing"""
    if missing:
        t.poke32(STATE, 0)
        return None
    st = t.buf(0x80)
    struct.pack_into('<I', t.mem, st - ARENA + 0x54, use & M)
    table = t.buf(0x200)
    struct.pack_into('<I', t.mem, st - ARENA + 0x78, table & M)   # the handle table the search reads
    t.poke32(STATE, st)
    return table


def _handle(t, which, stat=0):
    """a memory block handle: 0 in use, 1 freed, 2 junk, 3 null, 4 -1 (the magic word, then the state at +8)"""
    if which == 3:
        return 0
    if which == 4:
        return M
    p = t.buf(0x40)
    if which == 0:
        t.poke32(p, MAGIC)
    elif which == 1:
        t.poke32(p, FREED)
    else:
        t.poke32(p, 0x12345678)
    t.poke32(p + 8, stat)
    return p


def sdMemBlkDestroy(t):
    t.ret = 'r0'
    _trap(t)
    k = _k('sdMemBlkDestroy')
    table = _state(t, use=(k * 3) % 9 + 1, missing=(k % 6 == 5))
    h = (0, 0, 1, 3, 0, 2, 4, 0, 0, 1, 0, 3, 0, 2, 0, 0, 1, 4, 0, 0, 2, 0, 3, 0, 1)[k]
    s = (0, 0, 0, 0, 2, 0, 0, 1, 0, 0, 2, 0, 0, 0, 1, 2, 0, 0, 0, 2, 0, 1, 0, 0, 0)[k]
    p = _handle(t, h, stat=s)
    if table and k % 2 == 0 and p:
        t.poke32(table + 8 * (k % 7), p)     # the handle is in the library's table: the search finds it
    return [p]


def sdMemBlkCpuTransfer(t):
    t.ret = 'r0'
    _trap(t)
    c = _Calls(t)
    k = _k('sdMemBlkCpuTransfer')
    c.replace(TRANSFER, 'piipp', (0, 0, 0x6000001)[k % 3], 2)
    _state(t, use=k % 5, missing=(k % 6 == 5))
    h = (0, 0, 1, 3, 0, 2, 4, 0, 0, 1, 0, 3, 0, 2, 0, 0, 1, 4, 0, 0, 2, 0, 3, 0, 1)[k]
    p = _handle(t, h)
    return [p, t.u32(0, M)]
