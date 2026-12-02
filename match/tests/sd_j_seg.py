"""tests for match/src/sd_j_seg.c (tools/difftest.py; match/GUIDE.md says how they are written).

FUN_8c05d774 (the first transfer of a bank segment) and mlt_download_ex_cb (8C06138C, the MLT download's transfer
callback). Both run shallow: what they call needs the sound memory and the DMA (sdMemBlkTransfer and sdMemBlkServer
drive the hardware), so each callee is a recorder (_Calls) that notes its arguments, writes the out words the routine
reads (the user set's buffer, size and callback, the bank's header flag, the map, the handle's state), and returns the
value the case needs. The state (sd_state) is junk with the fields the routines read set by offset.

Each call's case is chosen by its number (_k): ROWS for FUN_8c05d774 (the errors, each bank header case, the transfer's
size from each of its three limits, the rounding to 32 bytes, the callback -1 that waits), and CB_ROWS for the callback
(the bytes taken off, the next piece, the next segment with data, the end)."""
import struct

from common import ARENA
from model import _Calls

M = 0xFFFFFFFF
STATE = 0x8C12E430
SYS_ERR = 0x8C064510
COUNTS = {}

SIGS = {
    'sdMemBlkGetUserSetPtr': 'pp>i', 'sdMemBlkGetUserSetSz': 'pp>i', 'sdMemBlkGetUserSetCallback': 'ppp>i',
    'sdBankIsHeader': 'pp>i', 'sdSndMemBlockGetMap': 'iipp>i', 'sdMemBlkGetStat': 'pp>i',
    'sdBankDownloadCalculateCheckSum': 'pi>i', 'sdMemBlkSetStat': 'pi>i', 'sdMemBlkSetPrm': 'ppipp>i',
    'sdMemBlkTransfer': 'pi>i', 'sdMemBlkServer': '>i', 'sdSysErrTrap': '-i',
    'FUN_8c05d774': 'pii>i', 'sdMltDownloadExFinish': '>i',
}

# the instructions no run here reaches, with the reason (match/GUIDE.md)
UNREACHED = {}

GET_PTR, GET_SZ, GET_CB = 0x8C05F530, 0x8C05F5A8, 0x8C05F4A8
BANK_HDR, GET_MAP, GET_STAT = 0x8C05DB40, 0x8C063EE4, 0x8C05F430
CHECK_SUM, SET_STAT, SET_PRM = 0x8C05DA5C, 0x8C05FC98, 0x8C05FAE8
TRANSFER, SERVER = 0x8C05FE60, 0x8C05FA68
FUN_774, DL_FINISH = 0x8C05D774, 0x8C0614DA
BUSY, NO_MAP, NOT_HEADER, OUT_OF_RANGE, BUSY_SEG = 0x0B000003, 0x09000110, 0x9000001, 0x9000005, 0x6000001
ROUTINE_CB = 0x8C06138C
BANK_CB = 0x8C05D9A8


def _k(name, n=25):
    """the number of this call of the routine's test, modulo n"""
    c = COUNTS.get(name, 0)
    COUNTS[name] = c + 1
    return c % n


def _w32(t, addr, off, v):
    struct.pack_into('<I', t.mem, addr - ARENA + off, v & M)


# (state, handle, is_header, the state's limit, the user set's size, the bank's size, the map's result, the map's
#  size, the handle's state, the callback (-1 waits), the state's type and number match: each 1 or 0; a handle of -1
#  is the value -1, not a pointer)
ROWS = [
    (0, 1, 1, 0x1000, 0x800, 0x2000, 0, 0x2000, 1, 0x5A, 1, 1),        # no library
    (1, 0, 1, 0x1000, 0x800, 0x2000, 0, 0x2000, 1, 0x5A, 1, 1),        # null handle
    (1, 1, 1, 0x1000, 0x800, 0x2000, BUSY, 0x2000, 1, 0x5A, 1, 1),     # the map's error goes on to the trap
    (1, 1, 1, 0x1000, 0x800, 0x2000, 0, 0x1000, 1, -1, 1, 1),          # the map is smaller than the bank: 0x9000005
    (1, 1, 1, 0x1000, 0x800, 0x2000, 0, 0x2000, 2, 0x5A, 1, 1),        # the handle busy: 0x6000001
    (1, 1, 1, 0x1000, 0x2000, 0x3000, 0, 0x3000, 1, -1, 1, 1),         # the limit is the least: waits
    (1, 1, 1, 0x2000, 0x800, 0x3000, 0, 0x3000, 1, -1, 1, 1),          # the user set is the least
    (1, 1, 1, 0x2000, 0x2000, 0x1001, 0, 0x1001, 1, 0x5A, 1, 1),      # the bank is the least, one more than a multiple of 32
    (1, 1, 1, 0x2000, 0x2000, 0x1000, 0, 0x1000, 1, 0x5A, 1, 1),      # the bank is the least, a multiple of 32
    (1, 1, 1, -0x45, 0x800, 0x2000, 0, 0x2000, 1, -1, 1, 1),          # a negative limit, rounded down
    (1, 1, 1, 0, 0x800, 0x2000, 0, 0x2000, 1, 0x5A, 1, 1),            # nothing to send
    (1, 1, 1, 0x1000, 0x800, 0x2000, NO_MAP, 0x2000, 1, 0x5A, 1, 1),  # the map's error, the transfer goes on
    (1, 1, 0, 0x1000, 0x800, 0x2000, 0, 0, 1, 0x5A, 0, 1),            # a bank of another type: 0x9000001
    (1, 1, 0, 0x1000, 0x800, 0x2000, 0, 0, 1, 0x5A, 1, 0),            # another number: 0x9000004
    (1, 1, 0, 0x1000, 0x800, 0x2000, 0, 0, 1, 0x5A, 1, 1),            # the rest: the user set is the least
    (1, 1, 0, 0x800, 0x1000, 0x2000, 0, 0, 1, -1, 1, 1),              # the rest: the limit is the least, waits
    (1, 1, 2, 0x1000, 0x800, 0, 0, 0, 1, 0x5A, 1, 1),                 # neither a bank nor a rest: the limit
    (1, 1, 2, 0x1200, 0x800, 0, 0, 0, 1, -1, 1, 1),                   # neither, waits
    (1, -1, 1, 0x1000, 0x800, 0x2000, 0, 0x2000, 2, 0x5A, 1, 1),      # the handle -1 is not checked for busy
    (1, 1, 1, 0, 0x800, 0x2000, 0, 0x2000, 1, -1, 1, 1),              # nothing to send, waits
    (1, 1, 0, 0x800, 0x800, 0x2000, 0, 0, 1, -1, 1, 1),               # the limit equals the user set: waits
    (1, 1, 1, 0x2000, 0x2000, 0x1000, 0, 0x1000, 1, 0x5A, 1, 1),     # the bank is the least, no more transfer
    (1, 1, 1, 0x1000, 0x800, 0, 0, 0, 1, -1, 1, 1),                   # an empty bank, waits
    (1, 1, 1, 0x1000, 0x800, 0x2000, 0, 0x2000, 1, 0x5A, 1, 1),       # a plain bank
]


def FUN_8c05d774(t):
    k = _k('FUN_8c05d774')
    t.shallow = True
    t.ret = 'r0'
    st_ok, hd, hdr, cap, size, bsz, mret, msz, stat, cb, m440, m448 = ROWS[k % len(ROWS)]
    c = _Calls(t)
    c.replace(SYS_ERR, '-i', 0, 1)                      # sdSysErrTrap: the error noted (not the routine's address)
    typ = t.u32(0, 0xFFFF)
    num = t.u32(0, M)                                   # the bank's number: its low byte is what the routine uses
    nb = ((num & 0xFF) ^ 0x80) - 0x80                   # the same byte as the routine keeps it (sign-extended)
    if st_ok:
        st = t.buf(0x500)
        t.poke32(STATE, st)
        t.poke32(st + 0x460, cap & M)
        t.poke32(st + 0x440, (typ if m440 else typ + 1) & M)
        t.poke32(st + 0x448, (nb if m448 else nb + 1) & M)
    else:
        t.poke32(STATE, 0)
    handle = {0: 0, 1: t.buf(0x40), -1: M}[hd]
    data = t.buf(0x40)
    _w32(t, data, 8, bsz)                               # the bank's size (its word at +8)
    _w32(t, data, 0, typ)
    ptr = t.buf(0x20)                                   # the sound memory block's address
    c.replace(GET_PTR, 'p-', 0, 2, put=((1, [data]),))
    c.replace(GET_SZ, 'p-', 0, 3, put=((1, [size]),))
    c.replace(GET_CB, 'p--', 0, 4, put=((1, [cb & M]), (2, [0x5A])))
    c.replace(BANK_HDR, 'p-', 0, 5, put=((1, [hdr]),))
    c.replace(GET_MAP, 'ii--', mret, 6, put=((2, [ptr]), (3, [msz])))
    c.replace(GET_STAT, 'p-', 0, 7, put=((1, [stat]),))
    c.replace(CHECK_SUM, 'pi>i', 0, 8)
    c.replace(SET_STAT, 'pi>i', 0, 9)
    c.replace(SET_PRM, 'ppipp>i', 0, 10)
    c.replace(TRANSFER, 'pi>i', 0, 11)
    c.replace(SERVER, '>i', 0, 12)
    return [handle, typ, num]


# (state's download record: the segment's handle, the bytes to do, the count of segments, the index, the bytes of the
#  current segment, the entries' download flags from index 1 (the rest are zero), the found entry's size; the
#  remaining bytes and the current bytes are relative to the segment's size)
CB_ROWS = [
    # (rem_extra, cur_extra, count, i0, flags of entries 0, 1, ..., dl_size)  rem = ssz + rem_extra,
    # cur = ssz + cur_extra; the loop looks at the entries from i0 + 1 to count
    (0, 0, 2, 0, (0, 0, 0), 0),          # nothing left: the download is finished
    (-5, 0, 2, 0, (0, 0, 0), 0),         # less left than the segment: finished
    (100, 5, 2, 0, (0, 0, 0), 0),        # the current segment's bytes are fewer: the next piece of it
    (3, 50, 2, 0, (0, 0, 0), 0),         # the bytes left are fewer: the next piece of it
    (200, 0, 3, 0, (0, 0, 1), 0x40),     # the segment done, the next found at 2 of 3: its piece, more to come
    (200, 0, 2, 0, (0, 0, 1), 0x40),     # the next found at 2 of 2: the download is done after it
    (200, 0, 3, 0, (0, 0, 0), 0),        # none has data: runs to the end
    (200, 0, 0, 0, (), 0),               # no segments
    (200, 0, 1, 0, (0, 1), 0x30),        # found at 1 of 1
    (200, 0, 2, 0, (0, 0, 0), 0),        # none, the last one passed
    (200, 0, 5, 2, (0, 0, 0, 0, 1), 0x10),   # from index 2 of 5, found at 4, more after it
    (200, 0, 4, 4, (0, 0, 0, 0), 0),     # the index is at the count: done
    (30, 0, 2, 0, (0, 1, 0), 0x18),      # found at 1 of 2 with fewer bytes left than its size
    (7, 0, 2, 0, (0, 1, 0), 0x40),       # found at 1 with 7 bytes left: the piece is 7
    (400, 0, 6, 1, (0, 0, 0, 0, 0, 0), 0),   # a run of empty segments to the end
    (200, 0, 3, 0, (0, 0, 0), 0),        # the same as above, with three
    (-200, 0, 2, 1, (0, 0, 0), 0),       # a negative count left: done
    (200, 0, 2, 0, (0, 0, 1), 0),        # found with a size of zero
]


def mlt_download_ex_cb(t):
    k = _k('mlt_download_ex_cb')
    t.shallow = True
    t.ret = 'r0'
    rem_x, cur_x, count, i0, flags, dl = CB_ROWS[k % len(CB_ROWS)]
    ssz = t.u32(0x10, 0x800)
    c = _Calls(t)
    arg = t.buf(0x20 + 64 * 0x20)
    seg = t.buf(0x40)                    # the segment's handle, the MLT's handle
    mlt = t.buf(0x40)
    sptr = t.buf(0x100)
    rem = ssz + rem_x
    cur = ssz + cur_x
    fields = [seg, rem & M, count, i0, t.u32(0, M), t.u32(0, 255), cur & M, mlt]
    for i, v in enumerate(fields):
        _w32(t, arg, 4 * i, v)
    for i in range(count + 2):           # the table, and the entries past it: the one past the count is flagged
        f = flags[i] if i < len(flags) else (1 if i == count + 1 else 0)
        ent = struct.pack('<8I', t.u32(0, 15), t.u32(0, 15), t.buf(16), t.u32(16, 64), f,
                          dl if f else t.u32(0, 0x100), 0, 0)
        t.mem[arg - ARENA + 0x20 + 0x20 * i:arg - ARENA + 0x40 + 0x20 * i] = ent
    c.replace(GET_PTR, 'p-', 0, 2, put=((1, [sptr]),))
    c.replace(GET_SZ, 'p-', 0, 3, put=((1, [ssz]),))
    c.replace(SET_PRM, 'ppipp>i', 0, 10)
    c.replace(FUN_774, 'pii>i', 0, 13)
    c.replace(DL_FINISH, '>i', 0, 14)
    return [arg]
