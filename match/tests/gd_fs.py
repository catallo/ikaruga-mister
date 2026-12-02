"""tests for match/src/gd_fs.c (tools/difftest.py; match/GUIDE.md says how they are written).

The file handle (Sega's GDFS_HANDLE, 84 bytes) is built in the test's memory: used at +0x4C, its sector count at
+0x10, the position at +0x14, the reads at +0x18, the error at +0x52. gdFsReMount and gdFsFinish call through the
interface table, which DAT_8c0d81a8 points at: the test's table has recorders (model.py's _Calls) in its routine
slots, so the routine's calls are logged and it gets the value the test chooses. Nothing else is called.
Each path is chosen by the call's number (_k), so every branch runs in the 25 calls."""
import struct

from model import _Calls
from common import ARENA

M = 0xFFFFFFFF
IF_PTR = 0x8C0D81A8                     # DAT_8c0d81a8: the interface table's pointer
COUNTS = {}
SEEK_CASES = [('null', 0), ('closed', 0), ('in', 0), ('neg', 0), ('big', 0), ('in', 1), ('neg', 1), ('big', 1),
              ('in', 2), ('neg', 2), ('big', 2), ('bad', 3), ('bad', 4), ('in', 1), ('neg', 2),
              ('lo', 0), ('lo', 1), ('lo', 2), ('hi', 0), ('hi', 1), ('hi', 2)]     # 22 cases: all in 25 calls


def _k(name, n=25):
    """the number of this call of the routine's test, modulo n"""
    c = COUNTS.get(name, 0)
    COUNTS[name] = c + 1
    return c % n


def _handle(t, used, fsctsize=0, ofs=0, trnsed=0, err=0):
    """a file handle (84 bytes) with those fields; used is 1 for an open file, 0 for a closed one"""
    h = t.buf(0x60)
    o = h - ARENA
    struct.pack_into('<I', t.mem, o + 0x10, fsctsize & M)
    struct.pack_into('<I', t.mem, o + 0x14, ofs & M)
    struct.pack_into('<I', t.mem, o + 0x18, trnsed & M)
    struct.pack_into('<h', t.mem, o + 0x4C, used)
    struct.pack_into('<h', t.mem, o + 0x52, err)
    return h


# ---------------------------------------------------------------- the routines

def gdFsSeek(t):
    k = _k('gdFsSeek')
    kind, typ = SEEK_CASES[k % len(SEEK_CASES)]
    fsz = t.u32(0, 300)
    ofs = t.u32(0, fsz)
    t.ret = 'r0'
    if kind == 'null':
        return [0, t.u32(0, 400), t.u32(0, 3)]
    if kind == 'closed':
        return [_handle(t, 0, fsz, ofs), t.u32(0, 400), t.u32(0, 3)]
    h = _handle(t, 1, fsz, ofs)
    base = {0: 0, 1: ofs, 2: fsz}.get(typ, 0)
    if kind == 'in':
        target = t.u32(0, fsz)                 # inside the file
    elif kind == 'neg':
        target = -t.u32(1, 50)                 # before its start
    elif kind == 'big':
        target = fsz + t.u32(1, 50)            # past its end
    elif kind == 'lo':
        target = 0                             # the first sector of the file
    elif kind == 'hi':
        target = fsz                           # the last one
    else:
        target = t.u32(0, 400)                 # any sector: the type is the bad one
    return [h, (target - base) & M, typ]


def gdFsGetNumRd(t):
    k = _k('gdFsGetNumRd', 3)
    t.ret = 'r0'
    if k == 0:
        return [0]
    if k == 1:
        return [_handle(t, 0, trnsed=t.u32(1, 99))]
    return [_handle(t, 1, trnsed=t.u32(0, 0x7FFFFFFF))]


def gdFsGetErrStat(t):
    k = _k('gdFsGetErrStat', 3)
    t.ret = 'r0'
    if k == 0:
        return [0]
    if k == 1:
        return [_handle(t, 0, err=t.rng.randint(-32768, 32767))]
    return [_handle(t, 1, err=t.rng.randint(-32768, 32767))]


def gdFsReMount(t):
    k = _k('gdFsReMount', 2)
    t.ret = 'r0'
    if k == 0:
        t.poke32(IF_PTR, 0)                    # not started: -1
    else:
        c = _Calls(t)
        ret = t.rng.choice((0, 5, 0x12345, M - 4, M))
        rec = c.recorder('', ret, 21)
        t.poke32(IF_PTR, t.words([0, 0, 0, 0, 0, rec, 0]))
    return []


def gdFsFinish(t):
    k = _k('gdFsFinish', 2)
    t.ret = None
    if k == 0:
        t.poke32(IF_PTR, 0)
    else:
        c = _Calls(t)
        rec = c.recorder('', 0, 22)            # the finish routine: logged, returns nothing
        t.poke32(IF_PTR, t.words([0, 0, 0, 0, 0, 0, rec]))
    return []
