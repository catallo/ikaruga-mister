"""tests for match/src/sd_l_dlcb.c (tools/difftest.py; match/GUIDE.md says how they are written).

sdBankDownloadExCallback (8C05D9A8), the transfer callback of a bank download, run deep: its memory block routines
(sdMemBlkGetUserSetPtr, sdMemBlkGetUserSetSz, sdMemBlkSetStat, sdMemBlkExecuteUserSetCallback, sdMemBlkSetPrm) are the
game's, on valid handles built as in sd_c_memblk_cb.py. Only sdMemBlkTransfer (the DMA queue: the hardware) and
sdSysErrTrap are recorders (model.py's _Calls). The download record (SdBankDl, sd_state+0x438, the argument) is built
by offset. ROWS gives each call's case: the finishing block's user set size, the bytes left after the piece is taken,
the limit, and the finishing block's callback (none, a recorder, -1)."""
import struct

from common import ARENA
from model import _Calls

M = 0xFFFFFFFF
STATE = 0x8C12E430
SYS_ERR = 0x8C064510
TRANSFER = 0x8C05FE60
MAGIC = 0x4B4C424D
COUNTS = {}

# the instructions no run here reaches, with the reason (match/GUIDE.md)
UNREACHED = {}

# (the transferred block's user set size, the bytes left after it is taken off, the finishing block's user set size,
#  the limit, the finishing block's callback: 0 none, 1 a recorder, 2 -1)
ROWS = [
    (0x100, -0x40, 0x200, 0x400, 1),    # less left than the piece: finished, the callback runs
    (0x100, 0, 0x200, 0x400, 0),        # nothing left: finished, no callback
    (0x100, 0x400, 0x200, 0x400, 1),    # the finishing block's size is the least: the next piece is that
    (0x100, 0x400, 0x800, 0x300, 2),    # the limit is the least: the next piece is the limit
    (0x100, 0x100, 0x800, 0x800, 1),    # the bytes left are the least (and -1 callback)
    (0x100, 0x400, 0x300, 0x300, 1),    # the finishing block's size equal to the limit
    (0x100, 0x400, 0x400, 0x800, 0),    # the finishing block's size equal to the bytes left
    (0x100, 0x400, 0x500, 0x500, 1),    # the size equal to the limit again, a bigger limit
    (0x200, 0x1000, 0x800, 0x200, 1),   # the limit least, a big rest
    (0x100, 0x400, 0x200, 0x100, 2),    # the limit below the block's size, the rest more
    (0x100, 1, 0x200, 0x400, 1),        # one byte left
    (0x100, 0x7FF0, 0x100, 0x7FF0, 0),  # a big rest, the block's size equal to the limit
]


def _k(name, n=25):
    """the number of this call of the routine's test, modulo n"""
    c = COUNTS.get(name, 0)
    COUNTS[name] = c + 1
    return c % n


def _w32(t, addr, off, v):
    struct.pack_into('<I', t.mem, addr - ARENA + off, v & M)


def _state(t):
    """the library's state: junk, sd_state set"""
    t.poke32(STATE, t.buf(0xD00))


def _handle(t, user_sz, user_cb):
    """a memory block in use (its magic word), with its user set's size and callback (the callback's argument: junk)"""
    p = t.buf(0x40)
    t.poke32(p, MAGIC)
    _w32(t, p, 0x10, user_sz)
    _w32(t, p, 0x14, user_cb)
    _w32(t, p, 0x18, t.u32(0, M))
    return p


def sdBankDownloadExCallback(t):
    t.ret = 'r0'
    k = _k('sdBankDownloadExCallback')
    s0, rem, s9, mx, cbk = ROWS[k % len(ROWS)]
    c = _Calls(t)
    c.replace(SYS_ERR, '-i', 0, 1)                      # sdSysErrTrap: the error noted (not the routine's address)
    c.replace(TRANSFER, 'pi>i', 0, 2)                   # sdMemBlkTransfer: the handle and the destination noted
    _state(t)
    cb = (0, _Calls(t).recorder('i', 0, 3), M)[cbk]     # the finishing block's callback: none, a logging one, -1
    h0 = _handle(t, s0, 0)                              # the transferred block: no callback
    done = _handle(t, s9, cb)
    data = t.buf(0x100)
    rec = t.buf(0x2C)                                   # the download record (SdBankDl)
    left = s0 + rem
    fields = [h0, data, t.u32(0, M), t.u32(0, M), t.u32(0, M), t.u32(0, M), left,
              t.u32(0, M), t.u32(0, M), done, mx]
    for i, v in enumerate(fields):
        _w32(t, rec, 4 * i, v)
    return [rec]
