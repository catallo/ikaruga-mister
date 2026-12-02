"""tests for match/src/sd_e_mlt.c (tools/difftest.py; match/GUIDE.md says how they are written).

The library's state (sd_state, 8C12E430) is junk with the fields the routines read set by offset (the trap's
callback zero, or a recorder). mlt_download_ex_work (8C0611AC, the work of sdMltDownloadEx) is a recorder that logs
its handle and returns what the test chooses; the rest runs as the game's code."""
import struct

from common import ARENA
from model import _Calls

M = 0xFFFFFFFF
STATE, RUNNING = 0x8C12E430, 0x8C12E42C
MLT_WORK = 0x8C0611AC
NO_INIT, HANDLE_NULL, PRM_ILLEGAL = 0x0D000001, 0x07000103, 0x03000002
BUSY, NO_MAP = 0x0B000003, 0x09000110

COUNTS = {}

# the instructions no run here reaches, with the reason (match/GUIDE.md)
UNREACHED = {}


def _k(name, n=25):
    """the number of this call of the routine's test, modulo n: the 25 calls take the cases in turn"""
    c = COUNTS.get(name, 0)
    COUNTS[name] = c + 1
    return c % n


def _state(t, cb=0):
    """the library's state: 0xD00 bytes of junk, the trap's callback (+0xC88) set to cb; sd_state and the running
    flag are poked. Returns the state's address."""
    st = t.buf(0xD00)
    struct.pack_into('<I', t.mem, st - ARENA + 0xC88, cb & M)
    t.poke32(STATE, st)
    t.poke32(RUNNING, 1)
    return st


def _no_state(t):
    t.poke32(STATE, 0)
    t.poke32(RUNNING, 0)


def _trap_state(t, k):
    """the library's state as the trap sees it: none, the callback zero, or a recorder callback"""
    if k % 3 == 0:
        _no_state(t)
    elif k % 3 == 1:
        _state(t, 0)
    else:
        _state(t, _Calls(t).recorder('iii', 0, 2))


# ---------------------------------------------------------------- the handle's mode

def mlt_set_mode(t):
    k = _k('mlt_set_mode')
    t.ret = 'r0'
    if k % 4 == 0:
        _no_state(t)
    else:
        _state(t, 0)
    handle = 0 if k % 5 == 1 else t.buf(0x80)
    mode = (0, 1, 2, -1, 1, 0, 0x10000)[k % 7]
    return [handle, mode & M]


# ---------------------------------------------------------------- sdMltDownloadEx

def sdMltDownloadEx(t):
    k = _k('sdMltDownloadEx')
    t.ret = 'r0'
    ret = (0, 0, BUSY, 0, NO_MAP, 0, PRM_ILLEGAL)[k % 7]
    _Calls(t).replace(MLT_WORK, 'p', ret, 7)
    _trap_state(t, k)
    return [t.buf(0x40)]


# ---------------------------------------------------------------- the work of sdMltDownloadEx

MLT_WORK_ADDR = 0x8C0611AC
MEMBLK_GET_PTR, MEMBLK_GET_SZ, MEMBLK_GET_CB = 0x8C05F530, 0x8C05F5A8, 0x8C05F4A8
MEMBLK_SET_STAT, MEMBLK_SET_PRM, MEMBLK_GET_STAT = 0x8C05FC98, 0x8C05FAE8, 0x8C05F430
DL_FINISH, DL_START, ALLOC = 0x8C0614DA, 0x8C05D774, 0x8C063D48
MLT_MAGIC = 0x544C4D53
STAT_WORD = 0x8C12E4E4
BUSY_ERR = 0x0B000003
NOT_MAPPED = 0x09000110

# (null handle, MLT magic, segments, the negative-size segment (-1: none), allocate's result, the body's size after
#  the header, the state's current size (+0x47C), the callback (-1 waits), the transfer's result, the trap's state
#  (1: callback zero, 2: a recorder), the segment found to download (-1: none; = segments: the state's own entry))
ROWS = [
    (1, 1, 2, -1, 0, 16, 0, -1, 0, 1, 0),
    (0, 1, 65, -1, 0, 16, 0, -1, 0, 1, 0),
    (0, 1, 3, 1, 0, 16, 0, 0, 0, 2, 2),
    (0, 1, 3, -1, NOT_MAPPED, 16, 0, -1, 0, 2, 2),
    (0, 1, 2, -1, 0, 0, 0, -1, 0, 1, 0),
    (0, 0, 0, -1, 0, 24, 7, 0, 0, 1, 0),
    (0, 0, 0, -1, 0, 24, 0, 0, 0, 2, 0),
    (0, 1, 1, -1, 0, 8, 0, -1, 0, 1, -1),
    (0, 1, 4, -1, 0, 5, 0, -1, 0, 1, 3),
    (0, 1, 4, -1, 0, 200, 0, 0, 0, 1, 3),
    (0, 1, 2, -1, 0, 16, 0, -1, 5, 2, 1),
    (0, 1, 2, -1, BUSY_ERR, 16, 0, -1, 0, 1, 0),
    (0, 1, 0, -1, 0, 16, 0, 0, 0, 1, -1),
    (0, 1, 2, -1, 0, 16, 0, -1, 0, 1, 2),
    (0, 1, 2, -1, 0, 16, 0, 0, 0, 2, 1),
    (0, 1, 1, 0, 0, 16, 0, -1, BUSY_ERR, 1, 0),
    (0, 0, 0, -1, 0, 40, 0, -1, 0, 1, 0),
    (0, 1, 3, -1, 0, 64, 0, -1, 0, 1, 0),
    (0, 1, 5, -1, 0, 16, 0, 0, 0, 1, 4),
    (0, 1, 64, -1, 0, 16, 0, 0, 0, 1, 63),
    (0, 0, 0, -1, 0, 8, 7, -1, 9, 2, 0),
    (1, 0, 0, -1, 0, 8, 0, 0, 0, 1, 0),
    (0, 1, 2, -1, 0, 16, 0, -1, 0, 1, -1),
    (0, 1, 3, 2, 0, 16, 0, 0, 0, 1, 1),
    (0, 1, 0, -1, 0, 0, 0, -1, 0, 1, -1),
]


def _put32(t, st, off, v):
    struct.pack_into('<I', t.mem, st - ARENA + off, v & M)


def _entry(t, i, neg, found):
    """one segment of the table: type, number, the sound memory block, its size (-1 for none), the download flag,
    the download's size"""
    sz = -1 if i == neg else t.u32(16, 64)
    dl = 1 if i == found else 0
    return struct.pack('<8I', t.u32(0, 15), t.u32(0, 15), t.buf(16), sz & M, dl, t.u32(16, 64), 0, 0)


def mlt_download_ex_work(t):
    k = _k('mlt_download_ex_work')
    t.ret = 'r0'
    null, magic, count, neg, alloc, tail, st47c, cb, fn, trap, found = ROWS[k % len(ROWS)]
    rec = 0 if trap == 1 else _Calls(t).recorder('iii', 0, 2)
    st = _state(t, rec)
    _put32(t, st, 0x47C, st47c)
    c = _Calls(t)
    if magic:
        head = struct.pack('<8I', MLT_MAGIC, 0, count, 0, 0, 0, 0, 0)
        ents = b''.join(_entry(t, i, neg, found) for i in range(min(count, 64)))
        blob = head + ents + bytes(t.rng.randrange(256) for _ in range(tail))
    else:
        blob = struct.pack('<I', 0x12345678) + bytes(t.rng.randrange(256) for _ in range(tail + 28))
    if count < 64 and magic and found == count:
        _put32(t, st, 0x484 + count * 0x20 + 0x10, 1)               # the entry past the table is the one found
    data = t.bytes(blob)
    if magic and count > 64:
        data = t.bytes(blob[:32])
    # the three getters of the memory block's user set: the buffer, its size, its callback and argument
    c.replace(MEMBLK_GET_PTR, 'p-', 0, 20, put=((1, [data]),))
    c.replace(MEMBLK_GET_SZ, 'p-', 0, 21, put=((1, [len(blob)]),))
    c.replace(MEMBLK_GET_CB, 'p--', 0, 22, put=((1, [cb & M]), (2, [0x5A])))
    c.replace(MEMBLK_SET_STAT, 'pi', 0, 23)
    c.replace(MEMBLK_SET_PRM, 'ppipp', 0, 24)
    c.replace(MEMBLK_GET_STAT, 'p-', 0, 25, put=((1, [1]),))
    c.replace(DL_FINISH, '', 0, 26)
    c.replace(DL_START, 'pii', fn, 27)
    c.replace(ALLOC, 'iipi', alloc, 28)
    return [0 if null else t.buf(0x40)]


# ---------------------------------------------------------------- the download's finish

MEMBLK_EXEC_CB = 0x8C05F370


def sdMltDownloadExFinish(t):
    k = _k('sdMltDownloadExFinish')
    t.ret = 'r0'
    st = _state(t, 0)
    _put32(t, st, 0x480, t.buf(0x40) if k % 3 else 0)
    c = _Calls(t)
    c.replace(MEMBLK_SET_STAT, 'pi', 0, 31)
    c.replace(MEMBLK_EXEC_CB, 'p', 0, 32)
    return []
