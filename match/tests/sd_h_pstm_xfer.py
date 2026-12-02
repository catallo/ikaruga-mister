"""tests for match/src/sd_h_pstm_xfer.c (tools/difftest.py; match/GUIDE.md says how they are written).

sdPstmTransferWaveData and its real use callback (sd_pstm_xfer_real_cb, 8C062E32). The library's state (sd_state, 8C12E430)
has the port table at +4 (sixteen records: the slot count at +9, the mode at +0x220 (0 to 3), the bank bytes at +0x218,
the positions at +0x238 and the counts at +0x248) and its bank table at +0x230 (eight bytes a bank: the sound memory's
address and size, set at random). The transfer records (DAT_8c12e524, 0x40 a port) are set by the test where a path needs
it. sdSndMemBlockGetMap runs as the game's code (its outputs are the bank table's, and its r4 is what the transfer's
mode check sees). The memory block calls (sdMemBlkSetRealUseCallback, sdMemBlkGetRealUseSz, sdMemBlkTransfer,
sdMemBlkGetUserSetCallback, sd_memblk_exec_real_trap), the sound memory's helpers (FUN_8c064170, FUN_8c064254) and the error
trap are recorders (model.py's _Calls). The path is chosen by the call's number (_k): no state, a null handle, a null memory
block, a slot the port does not have, a block that does not fit, a transfer to a free slot, the same to a slot whose first
block is set, and the modes 0 to 3 with the banks."""
import struct

from common import ARENA
from model import _Calls

M = 0xFFFFFFFF
STATE = 0x8C12E430
SYS_ERR = 0x8C064510
SET_CB, GET_SZ, TRANSFER = 0x8C05FB88, 0x8C05F3B8, 0x8C05FE60
GET_USER_CB, EXEC_TRAP = 0x8C05F4A8, 0x8C05F2FC
FUN_170, FUN_254 = 0x8C064170, 0x8C064254
XFER_CB = 0x8C062E32
TABLE = 0x8C12E524
COUNTS = {}

# the callees as recorders, and the callback's own callees
# (an out pointer into the routine's own frame is passed over with '-': its address differs with the frame's layout)
SIGS = {'sdMemBlkSetRealUseCallback': 'ppp>i', 'sdMemBlkGetRealUseSz': 'p->i', 'sdMemBlkTransfer': 'pi>i',
        'FUN_8c064170': 'i-', 'FUN_8c064254': 'ii', 'sdSysErrTrap': 'ii', 'sdMemBlkGetUserSetCallback': 'p--',
        'sd_memblk_exec_real_trap': 'p>i'}

# the instructions no run here reaches, with the reason (match/GUIDE.md)
UNREACHED = {}

PRM = 0x3000001


def _k(name, n=25):
    """the number of this call of the routine's test, modulo n"""
    c = COUNTS.get(name, 0)
    COUNTS[name] = c + 1
    return c % n


def _state(t):
    """the library's state: 0xD00 bytes of junk, the bank table at +0x230 (the sound memory's address and size of each of
    the sixteen banks, a size of 0x100 to 0x3000), and the port table at +4 (sixteen records)"""
    st = t.buf(0xD00)
    t.poke32(STATE, st)
    o = st - ARENA
    for b in range(16):
        struct.pack_into('<II', t.mem, o + 0x230 + 8 * b, t.u32(0x10000, 0x7FFF00) & ~3, t.u32(0x100, 0x3000) & ~15)
    struct.pack_into('<I', t.mem, o + 4, _records(t) & M)
    return st


def _records(t):
    """the port table: sixteen records (0x2A0 bytes): a slot count (0 to 4), the mode (0 to 3), the bank bytes (0 to 15),
    the positions (0, or a multiple of 0x100 below the block sizes) and the counts"""
    base = t.buf(16 * 0x2A0)
    o = base - ARENA
    for p in range(16):
        r = o + p * 0x2A0
        t.mem[r + 9] = t.u32(0, 4)
        struct.pack_into('<i', t.mem, r + 0x220, t.u32(0, 3))
        for i in range(4):
            t.mem[r + 0x218 + i] = t.u32(0, 15)
            struct.pack_into('<i', t.mem, r + 0x238 + 4 * i, t.u32(0, 3) * 0x100 if t.u32(0, 1) else 0)
            struct.pack_into('<i', t.mem, r + 0x248 + 4 * i, t.u32(0, 5))
    return base


def _handle(t, port):
    """a handle: a work (0x70 bytes) whose first byte is the port number"""
    h = t.buf(0x70)
    t.mem[h - ARENA] = port & 0xFF
    return h


def _recorders(t, size, ptr, cb_val, arg_val, pos_flag):
    """the memory block calls and the sound memory's helpers as recorders (the size and the pointer they give back)"""
    c = _Calls(t)
    c.replace(SET_CB, 'ppp>i', 0, 1)
    c.replace(GET_SZ, 'p->i', 0, 2, put=((1, [size]),))
    c.replace(TRANSFER, 'pi>i', 0, 3)
    c.replace(FUN_170, 'i-', 0, 4, put=((1, [ptr]),))
    c.replace(FUN_254, 'ii', 0, 5)
    c.replace(SYS_ERR, 'ii', 0, 6)


def sdPstmTransferWaveData(t):
    k = _k('sdPstmTransferWaveData')
    t.ret = 'r0'
    path = k % 8
    port = t.u32(0, 15)
    slot = t.u32(0, 3)
    size = t.u32(1, 8) * 0x100
    ptr = t.u32(0x10000, 0x7FFF00) & ~3
    if path == 0:
        t.poke32(STATE, 0)
        _recorders(t, size, ptr, 0, 0, 0)
        return [_handle(t, port), slot, t.buf(0x40)]
    if path == 1:
        _state(t)
        _recorders(t, size, ptr, 0, 0, 0)
        return [0, slot, t.buf(0x40)]
    st = _state(t)
    handle = _handle(t, port)
    rec = struct.unpack_from('<I', t.mem, st - ARENA + 4)[0] - ARENA + port * 0x2A0
    _recorders(t, size, ptr, 0, 0, 0)
    if path == 2:
        return [handle, slot, 0]
    if path == 3:
        t.mem[rec + 9] = slot & 0xFF                # the slot is not the port's (the count is the slot number)
        return [handle, slot, t.buf(0x40)]
    # the port has the slot; the block's table entry and position
    t.mem[rec + 9] = 4
    t.mem[rec + 0x218 + slot] = t.u32(0, 15)
    bank = t.mem[rec + 0x218 + slot]
    ent = TABLE + port * 0x40 + slot * 0x10
    if path == 4:
        _recorders(t, 0x40000, ptr, 0, 0, 0)        # a block too big for any bank: the block does not fit
        return [handle, slot, t.buf(0x40)]
    if path == 5:
        t.poke32(ent + 0xC, 0)
        struct.pack_into('<I', t.mem, rec + 0x238 + 4 * slot, 0)
        # the block is the whole bank's size: it fills the bank exactly (the position wraps)
        whole = struct.unpack_from('<I', t.mem, st - ARENA + 0x230 + 8 * bank + 4)[0]
        _recorders(t, whole, ptr, 0, 0, 0)
        return [handle, slot, t.buf(0x40)]
    if path == 6:
        t.poke32(ent + 0xC, 1)                      # the slot's first block is set: its callees run first
        struct.pack_into('<I', t.mem, rec + 0x238 + 4 * slot, 0x200)
        _recorders(t, 0x100, ptr, 0, 0, 0)
        return [handle, slot, t.buf(0x40)]
    # path 7: the mode and the bank as the record gives them, a flag and a position at random
    t.poke32(ent + 0xC, t.u32(0, 1))
    struct.pack_into('<I', t.mem, rec + 0x238 + 4 * slot, t.u32(0, 3) * 0x100 if t.u32(0, 1) else 0)
    _recorders(t, size, ptr, 0, 0, 0)
    return [handle, slot, t.buf(0x40)]


def sd_pstm_xfer_real_cb(t):
    k = _k('sd_pstm_xfer_real_cb')
    t.ret = 'r0'
    memblk = t.buf(0x40)
    rec = t.buf(0x10)
    struct.pack_into('<I', t.mem, rec - ARENA + 8, memblk & M)
    c = _Calls(t)
    c.replace(GET_USER_CB, 'p--', 0, 1, put=((1, [t.u32(0, M)]), (2, [t.u32(0, M)])))
    c.replace(SET_CB, 'ppp>i', 0, 2)
    c.replace(EXEC_TRAP, 'p>i', (0, 1, 0x7000103)[k % 3], 3)
    return [rec]
