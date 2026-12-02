"""tests for match/src/gd_ci.c (tools/difftest.py; match/GUIDE.md says how they are written).

The routines run as the game's code in both runs, except the library's routines they call: the file system's
(gdFs*, at their own addresses), the error message builder (FUN_8c021984), the error function (FUN_8c02192e) and the
work area (gdCiGetGdfsWork). Those are replaced by recorders (model.py's _Calls) that log their arguments and give
back what the test chooses (the file size, the directory entry, the stat). FUN_8c021902 and FUN_8c021924 (the
table's entries) run as the game's code, on a table the test sets (eight entries at 8C117208, 12 bytes each).
Each routine's path is chosen by the call's number (_k), so every branch runs in the 25 calls."""
import struct

from model import _Calls
from common import ARENA

M = 0xFFFFFFFF
TABLE = 0x8C117208
GDFS_OPEN, GDFS_CLOSE = 0x8C0237D8, 0x8C022EE0
GDFS_GET_FILE_SIZE, GDFS_GET_DIRINFO = 0x8C022F18, 0x8C0237C2
GDFS_REQ_RD32, GDFS_STOP_RD, GDFS_GET_STAT = 0x8C023170, 0x8C0234BE, 0x8C023490
GDFS_GET_NUM_RD, GDFS_TELL, GDFS_CHANGE_DIR, GDFS_SEEK = 0x8C0234A8, 0x8C022FB2, 0x8C022EC8, 0x8C022F66
GDCI_WORK = 0x8C02147A                  # gdCiGetGdfsWork
PRINT = 0x8C021984                      # FUN_8c021984: the message builder
ERR_CALL = 0x8C02192E                   # FUN_8c02192e: the error function
COUNTS = {}
ALPHA = b'ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789._'
NAME_TEXT = [b'GAME.BIN', b'SND/BGM01.ADX', b'', b'X']


def _k(name, n=25):
    """the number of this call of the routine's test, modulo n"""
    c = COUNTS.get(name, 0)
    COUNTS[name] = c + 1
    return c % n


def _print_stubs(t):
    """the message builder and the error function replaced by recorders (their arguments noted)"""
    c = _Calls(t)
    c.replace(PRINT, 'ppi', 0, 1)
    c.replace(ERR_CALL, 'p', 0, 2)
    return c


def _name(t, k):
    """a file name in memory (NUL-terminated), by the call's number"""
    return t.bytes(NAME_TEXT[k % len(NAME_TEXT)] + b'\0')


def _entry(t, used=1, hn=None, state=0):
    """an entry of the table of open files: used, its handle, its state (12 bytes)"""
    if hn is None:
        hn = t.buf(0x54)
    return t.words([used, hn, state])


def _dirrec(t):
    """a directory record table (dir_num, max_ent, dir_fad, pad, then 44-byte entries): 0 to 6 entries, some of them
    directories (flag bit 1); returns (its address, the count)"""
    n = t.u32(0, 6)
    ents = b''
    for _ in range(n):
        name = bytes(t.rng.choice(ALPHA) for _ in range(t.u32(0, 31)))
        flag = t.rng.getrandbits(8)
        flag = flag | 2 if t.u32(0, 2) == 0 else flag & ~2 & 0xFF
        ents += struct.pack('<iiBB', t.u32(0, 0x7FFFFFFF), t.u32(0, 0x7FFFFFFF), flag, t.u32(0, 255))
        ents += name.ljust(32, b'\0') + bytes(2)
    return t.bytes(struct.pack('<iiii', n, 8, t.u32(0, 1000), 0) + ents), n


def _work(t, dirrec):
    """the file system's work area: its current directory (the record table) at +0x10"""
    return t.words([0, 0, 0, 0, dirrec])


def _table(t, free):
    """the eight entries of the table at 8C117208: the entry free is 0 (or none, when free is None)"""
    for i in range(8):
        t.poke32(TABLE + 12 * i, 0 if i == free else 1)


# ---------------------------------------------------------------- the routines

def gdCiExecServer(t):
    for i in range(8):
        t.poke32(TABLE + 12 * i, t.u32(0, 3))
    t.ret = None
    return []


def gdCiEntryErrFunc(t):
    k = _k('gdCiEntryErrFunc', 4)
    t.ret = None
    f = t.rng.getrandbits(32) | 1 if k & 1 else 0
    o = t.rng.getrandbits(32) | 1 if k & 2 else 0
    return [f, o]


def gdCiGetFileSizeEx(t):
    k = _k('gdCiGetFileSizeEx', 4)
    c = _print_stubs(t)
    c.replace(GDFS_OPEN, 'pi>p', t.buf(0x54), 3)
    size = t.rng.getrandbits(32)
    c.replace(GDFS_GET_FILE_SIZE, 'p-', 0 if k % 3 == 0 else 1, 4, put=[(1, [size])])
    c.replace(GDFS_CLOSE, 'p', 0, 5)
    t.ret = 'r0'
    name = 0 if k % 4 == 0 else _name(t, k)
    return [name, t.rng.getrandbits(32)]


def gdCiGetFileSize(t):
    k = _k('gdCiGetFileSize', 5)
    c = _print_stubs(t)
    case = k % 5                        # no name, found, busy, not found, another error
    ret = (0, 0, M - 12, M - 7, M - 4)[case]
    info = [t.u32(0, 0x7FFFFFFF), t.u32(0, 0x7FFFFFFF), t.rng.getrandbits(8)]
    c.replace(GDFS_GET_DIRINFO, 'p-', ret, 3, put=[(1, info)])
    t.ret = 'r0'
    return [0 if case == 0 else _name(t, k)]


def gdCiOpen(t):
    k = _k('gdCiOpen', 6)
    c = _print_stubs(t)
    case = k % 6                        # no name, flag set, table full, will not open, opens, opens
    free = None if case == 2 else t.u32(0, 7)
    _table(t, free)
    hn = 0 if case == 3 else t.buf(0x54)
    c.replace(GDFS_OPEN, 'pi>p', hn, 6)
    t.ret = 'r0'
    name = 0 if case == 0 else _name(t, k)
    flag = t.u32(1, 9) if case == 1 else 0
    return [name, t.rng.getrandbits(32), flag]


def gdCiClose(t):
    k = _k('gdCiClose', 2)
    c = _Calls(t)
    c.replace(GDFS_STOP_RD, 'p>i', 0, 7)
    c.replace(GDFS_CLOSE, 'p', 0, 8)
    t.ret = None
    return [_entry(t, 1, state=0 if k == 0 else t.u32(1, 3))]


def gdCiSeek(t):
    k = _k('gdCiSeek', 5)
    c = _Calls(t)
    ret = (0, M - 12, M - 15, M - 16, 0)[k % 5]     # ok, busy (no report), bad type, out of the file, ok
    c.replace(GDFS_SEEK, 'pii>i', ret, 9)
    c.replace(GDFS_TELL, 'p>i', t.u32(0, 0xFFFF), 10)
    _print_stubs(t)
    t.ret = 'r0'
    return [_entry(t), t.rng.getrandbits(32), t.rng.getrandbits(32)]


def gdCiTell(t):
    c = _Calls(t)
    c.replace(GDFS_TELL, 'p>i', t.u32(0, 0xFFFF), 11)
    t.ret = 'r0'
    return [_entry(t)]


def gdCiReqRd(t):
    k = _k('gdCiReqRd', 4)
    c = _print_stubs(t)
    ret = (5, 0, M - 12, M - 18)[k % 4]        # a request made, made with 0, busy, another error
    c.replace(GDFS_REQ_RD32, 'pii>i', ret, 12)
    t.ret = 'r0'
    return [_entry(t), t.u32(0, 40), t.buf(0x800)]


def gdCiStopTr(t):
    c = _Calls(t)
    c.replace(GDFS_STOP_RD, 'p>i', t.u32(0, 9), 13)
    t.ret = None
    return [_entry(t, state=t.u32(0, 3))]


def gdCiGetStat(t):
    k = _k('gdCiGetStat', 5)
    c = _Calls(t)
    c.replace(GDFS_GET_STAT, 'p>i', (0, 1, 2, 3, 5)[k % 5], 14)   # none, ended, reading, another, busy
    t.ret = 'r0'
    return [_entry(t, state=t.u32(0, 3))]


def gdCiGetSctLen(t):
    t.ret = 'r0'
    return []


def gdCiGetNumTr(t):
    c = _Calls(t)
    c.replace(GDFS_GET_NUM_RD, 'p>i', t.u32(0, 0x7FFFFFFF), 15)
    t.ret = 'r0'
    return [_entry(t)]


def gdCiChangeDir(t):
    k = _k('gdCiChangeDir', 3)
    c = _print_stubs(t)
    c.replace(GDFS_CHANGE_DIR, 'p>i', (0, 1)[k % 2], 16)
    t.ret = 'r0'
    return [0 if k % 3 == 2 else _name(t, k)]


def gdCiGetNumFiles(t):
    c = _Calls(t)
    dirrec, _ = _dirrec(t)
    c.replace(GDCI_WORK, '', _work(t, dirrec), 17)
    t.ret = 'r0'
    return []


def gdCiIsExistFile(t):
    k = _k('gdCiIsExistFile', 5)
    c = _print_stubs(t)
    case = k % 5                        # no name, found, busy, not found, another error
    ret = (0, 0, M - 12, M - 7, M - 4)[case]
    info = [t.u32(0, 0x7FFFFFFF), t.u32(0, 0x7FFFFFFF), t.rng.getrandbits(8)]
    c.replace(GDFS_GET_DIRINFO, 'p-', ret, 18, put=[(1, info)])
    t.ret = 'r0'
    return [0 if case == 0 else _name(t, k)]


def gdCiLoadDirInfo(t):
    k = _k('gdCiLoadDirInfo', 4)
    c = _print_stubs(t)
    dirrec, _ = _dirrec(t)
    c.replace(GDCI_WORK, '', _work(t, dirrec), 19)
    case = k % 4                        # no output, no count, the count reached early, the list ends first
    out = 0 if case == 0 else t.buf(48 * 8)
    mx = (0, 0, t.u32(1, 3), t.u32(4, 9))[case]
    t.ret = 'r0'
    return [out, mx]


def gdCiGetMaxByteRate(t):
    t.ret = 'r0'
    return []
