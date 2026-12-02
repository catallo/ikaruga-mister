"""tests for match/src/sd_j_dl.c (tools/difftest.py; match/GUIDE.md says how they are written).

FUN_8c05d478 (a bank's download start), sdBankDownloadSimple (a whole bank into its sound memory block) and
sdBankDownloadCallback (the bank download's transfer callback, which returns the SR it leaves). All three run shallow:
the memory block routines drive the DMA (sdMemBlkTransfer, sdMemBlkServer), so each callee is a recorder (_Calls) that
notes its arguments, writes the out words the routine reads, and returns what the case needs. The state (sd_state) is
junk with the fields the routines read set by offset. Each call's case is chosen by its number (_k)."""
import struct

from common import ARENA
from model import _Calls

M = 0xFFFFFFFF
STATE = 0x8C12E430
SYS_ERR = 0x8C064510
COUNTS = {}

SIGS = {
    'sdMemBlkGetUserSetPtr': 'p-', 'sdSndMemBlockGetMap': 'ii--', 'sdMemBlkSetStat': 'pi>i',
    'sdMemBlkSetPrm': 'ppipp>i', 'sdMemBlkTransfer': 'pi>i', 'sdSysErrTrap': '-i',
    'sdBankDownloadSimple': 'pic>i', 'sdMemBlkGetRealUseSz': 'p-', 'sd_memblk_exec_real_trap': 'p>i',
}

# the instructions no run here reaches, with the reason (match/GUIDE.md)
UNREACHED = {}

GET_PTR, GET_MAP, SET_STAT, SET_PRM, TRANSFER = 0x8C05F530, 0x8C063EE4, 0x8C05FC98, 0x8C05FAE8, 0x8C05FE60
SYS_ERR_ADDR = SYS_ERR
SIMPLE, GET_REAL_SZ, REAL_TRAP = 0x8C05D5D6, 0x8C05F3B8, 0x8C05F2FC
NO_LIB, NO_HANDLE, BAD_HANDLE_BUSY = 0xD000001, 0x7000103, 0x6000001
NO_MAP, NOT_TYPE, BAD_BANK, NOT_NUM = 0x9000110, 0x9000001, 0x9000002, 0x9000004
CB_ADDR = 0x8C05D6BC


def _k(name, n=25):
    """the number of this call of the routine's test, modulo n"""
    c = COUNTS.get(name, 0)
    COUNTS[name] = c + 1
    return c % n


def _w32(t, addr, off, v):
    struct.pack_into('<I', t.mem, addr - ARENA + off, v & M)


def _bank(t, typ, bsz, b4):
    """a bank's data (a user set): its type, byte 4 and its size (the word at +8), junk after"""
    d = t.buf(0x40)
    _w32(t, d, 0, typ)
    t.mem[d - ARENA + 4] = b4 & 0xFF
    _w32(t, d, 8, bsz)
    return d


# FUN_8c05d478: (state, handle, the cap (+0x460), the handle's state (+0x45C), the map's result, the map's size,
#  the bank's size, the type matches, the byte 4 is 2, the case of the cap (0 Simple by the 0x800000, else main))
F_ROWS = [
    (0, 1, 0x1000, 5, 0, 0x2000, 0x2000, 1, 1),        # no library
    (1, 0, 0x1000, 5, 0, 0x2000, 0x2000, 1, 1),        # null handle
    (1, 1, 0x800000, 5, 0, 0x2000, 0x2000, 1, 1),      # the limit is 0x800000: the simple form
    (1, 1, 0, 5, 0, 0x2000, 0x2000, 1, 1),             # no limit: the simple form
    (1, 1, -5, 5, 0, 0x2000, 0x2000, 1, 1),            # a negative limit: the simple form
    (1, 1, 0x1000, 5, 0, 0x2000, 0x800, 1, 1),         # the bank fits the limit: the simple form
    (1, 1, 0x1000, 5, 0, 0x2000, 0x1000, 1, 1),        # the bank is the limit: the simple form
    (1, 1, 0x1000, 0, 0, 0x2000, 0x2000, 1, 1),        # the handle is none (0): busy
    (1, 1, 0x1000, -1, 0, 0x2000, 0x2000, 1, 1),       # the handle is -1: busy
    (1, 1, 0x1000, 5, 0, 0x2000, 0x2000, 0, 1),        # another type: 0x9000001
    (1, 1, 0x1000, 5, 0, 0x2000, 0x2000, 1, 0),        # byte 4 not 2: 0x9000002
    (1, 1, 0x1000, 5, 0, 0x2000, 0x1FFF, 1, 1),        # the map is too small: 0x9000002
    (1, 1, 0x1000, 5, 0, 0x2000, 0x2000, 1, 1),        # the map is the bank's size: the transfer starts
    (1, 1, 0x1000, 5, NO_MAP, 0x3000, 0x2000, 1, 1),   # the map's error, the transfer still goes on
    (1, 1, 0x1000, 5, NO_MAP, 0x3000, 0x2000, 0, 1),   # the map's error, then another type
    (1, 1, 0x1000, 5, 0, 0x2000, 0x2000, 1, 1),        # the transfer, a second time
    (1, 1, 0x1000, 5, 0, 0x2000, 0x1000, 1, 1),        # the bank is the limit: 0x1000 with a map of 0x2000
    (1, 1, 0x2000, 5, 0, 0x1000, 0x1000, 1, 1),        # a bank smaller than the limit: the simple form
    (1, 1, 0x1000, 7, 0, 0x3000, 0x3000, 1, 1),        # the bank bigger than the limit, a larger map
    (1, 1, 0x1000, 5, 0, 0x2000, 0x2000, 0, 0),        # another type and byte 4: the type first
    (1, 1, 0x1000, 5, 0, 0x2000, 0x2000, 1, 1),        # a plain transfer
]


def FUN_8c05d478(t):
    k = _k('FUN_8c05d478')
    t.shallow = True
    t.ret = 'r0'
    st_ok, hd, cap, busy, mret, msz, bsz, typ_ok, b4_ok = F_ROWS[k % len(F_ROWS)]
    c = _Calls(t)
    c.replace(SYS_ERR, '-i', 0, 1)
    typ = t.u32(0, 0xFFFF)
    num = t.u32(0, M)                          # the bank's number, as the caller passes it (all 32 bits)
    if st_ok:
        st = t.buf(0x500)
        t.poke32(STATE, st)
        t.poke32(st + 0x460, cap & M)
        t.poke32(st + 0x45C, busy & M)
    else:
        t.poke32(STATE, 0)
    handle = t.buf(0x40) if hd else 0
    data = _bank(t, typ if typ_ok else typ + 1, bsz, 2 if b4_ok else 3)
    ptr = t.buf(0x20)
    c.replace(GET_PTR, 'p-', 0, 2, put=((1, [data]),))
    c.replace(GET_MAP, 'ii--', mret, 3, put=((2, [ptr]), (3, [msz])))
    c.replace(SET_STAT, 'pi>i', 0, 4)
    c.replace(SET_PRM, 'ppipp>i', 0, 5)
    c.replace(TRANSFER, 'pi>i', 0, 6)
    c.replace(SIMPLE, 'pic>i', 0, 7)
    return [handle, typ, num]


# sdBankDownloadSimple: (the map's result, the map's ptr (0: none), the map's size, the user set's bank type
#  matches, its byte 4 is 2, the bank's size (at +8), the transfer's result)
S_ROWS = [
    (NO_MAP, 0x100, 0x200, 1, 1, 0x80, 0),       # the map's error goes to the trap
    (0, 0, 0x200, 1, 1, 0x80, 0),                # no sound memory block: 0x9000110
    (0, 0x100, 0, 1, 1, 0x80, 0),                # a size of 0: 0x9000110
    (0, 0x100, 0x200, 0, 1, 0x80, 0),            # another type: 0x9000001
    (0, 0x100, 0x200, 1, 0, 0x80, 0),            # byte 4 not 2: 0x9000002
    (0, 0x100, 0x200, 1, 1, 0x300, 0),           # the bank bigger than the block: 0x9000002
    (0, 0x100, 0x200, 1, 1, 0x200, 0),           # the bank is the block: transferred
    (0, 0x100, 0x200, 1, 1, 0x80, 0x9000006),    # transferred, the transfer's error returned
    (0, 0x100, 0x200, 1, 1, 0x80, 0),            # transferred
    (0, 0x100, 0x1, 1, 1, 0x1, 0),               # a size of one
    (0, 0x100, 0x200, 1, 1, 0x80, 0),
    (0, 0x100, 0x200, 0, 0, 0x300, 0),           # another type first
]


def sdBankDownloadSimple(t):
    k = _k('sdBankDownloadSimple')
    t.ret = 'r0'
    t.shallow = True
    mret, ptr, sz, typ_ok, b4_ok, bsz, tr = S_ROWS[k % len(S_ROWS)]
    c = _Calls(t)
    c.replace(SYS_ERR, '-i', 0, 1)
    typ = t.u32(0, 0xFFFF)
    num = t.u32(0, 0xFF)                       # the number's low byte is what the routine uses
    handle = t.buf(0x40)
    data = _bank(t, typ if typ_ok else typ + 1, bsz, 2 if b4_ok else 3)
    mptr = t.buf(0x20) if ptr else 0
    c.replace(0x8C063EE4, 'ii--', mret, 2, put=((2, [mptr]), (3, [sz])))
    c.replace(GET_PTR, 'p-', 0, 3, put=((1, [data]),))
    c.replace(TRANSFER, 'pi>i', tr, 4)
    return [handle, typ, num]


def sdBankDownloadCallback(t):
    k = _k('sdBankDownloadCallback')
    t.ret = 'r0'
    t.shallow = True
    sz, left_extra, real_busy = CB_ROWS[k % len(CB_ROWS)]
    c = _Calls(t)
    c.replace(SYS_ERR, '-i', 0, 1)
    arg = t.buf(0x60)                          # the download record (+0x438 of the state)
    handle = t.buf(0x40)
    real = t.buf(0x40) if real_busy else 0
    left = sz + left_extra
    _w32(t, arg, 0, handle)
    _w32(t, arg, 4, t.u32(0, M))               # the user set's position
    _w32(t, arg, 20, t.u32(0, M))              # the sound memory block's position
    _w32(t, arg, 24, left & M)                 # the bytes still to do
    _w32(t, arg, 36, real)                     # the real use's handle (0 when none)
    c.replace(GET_REAL_SZ, 'p-', 0, 2, put=((1, [sz & M]),))
    c.replace(SET_STAT, 'pi>i', 0, 3)
    c.replace(REAL_TRAP, 'p>i', 0, 4)
    c.replace(SET_PRM, 'ppipp>i', 0, 5)
    c.replace(TRANSFER, 'pi>i', 0, 6)
    return [arg]


# sdBankDownloadCallback: (the size the block took, the bytes left beyond it (negative: none left), the real use's
#  handle is there)
CB_ROWS = [
    (0x100, 0, 1),           # the last piece: none left
    (0x100, -0x20, 1),       # less left than taken: none left
    (0x100, 0x200, 1),       # more left: the next piece is the block's size
    (0x100, 0x10, 1),        # more left: the next piece is what is left
    (0x40, 0, 0),            # the last piece, no real use's handle
    (0, 0x40, 1),            # nothing taken: the next piece is empty
    (0x80, 0x80, 0),         # the piece equal to what is left after it
    (0x100, 0x101, 1),       # one more byte than the block's size
    (0x20, 0x21, 0),
    (0x7, 0x100, 1),
    (0x100, 0x3, 0),
    (0x10, -0x1, 1),
    (0x200, 0x2, 1),
    (0x1, 0x1, 1),
    (0x100, 0x100, 1),
    (0x300, 0x300, 0),
]
