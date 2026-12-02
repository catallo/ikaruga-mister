"""tests for match/src/sd2_snd.c (tools/difftest.py; match/GUIDE.md says how they are written).

The library's state (sd_state, 8C12E430) is a block of junk in the test's memory, with the fields the routines read
set by offset (the callback at +0xC88 is zero, so the error trap of the game's sdSysErrTrap, run as it is, only
records the error). The host command queue (FUN_8c05eb6c, which copies 20 bytes of the command it is given), the
PCM stream port's stop (sdPstmStopWrk) and the sound memory's copy routine (FUN_8c02b450, the transfer to 0xA0800000
and up) are recorders (model.py's _Calls) that log their arguments and return what the test chooses: the sound
memory is never written here. Everything else runs as the game's code in both runs."""
import struct

from common import ARENA
from model import _Calls

M = 0xFFFFFFFF
STATE = 0x8C12E430
CMD_QUEUE, COPY, PSTM_STOP = 0x8C05EB6C, 0x8C02B450, 0x8C062BC4
COUNTS = {}

# the host command queue's errors the test's recorders return (sg_sd.h's SDE_ERR): buffer full, and the driver busy
BUF_FULL, BUSY = 0x0A000001, 0x0B000003

# the bank tests' cases, one per call (call k takes CASES[k]): a bank type (sg_sd.h's SDE_DATA_TYPE, the four
# characters as a word; the eight known ones and three that are not) and a bank number at the limits of each type
# (the MIDI banks 16, the DRM bank 2 in the allocation and 16 in the map, the FX banks 1), zero, and negative ones
CASES = (
    (0x42534D53, 0), (0x42534D53, 15), (0x42534D53, 16), (0x42504D53, 0), (0x42504D53, 16),
    (0x42444D53, 1), (0x42444D53, 2), (0x42534F53, 15), (0x42534F53, 16), (0x52535053, 16),
    (0x52535053, 15), (0x42504653, 0), (0x42504653, 1), (0x424F4653, 0), (0x424F4653, 1),
    (0x57504653, 0), (0x57504653, 1), (0x56524453, 0), (0x544C4D53, 5), (0x12345678, 1),
    (0x42534D53, 0xFF), (0x42444D53, 0x80), (0x42444D53, 15), (0x42444D53, 16), (0x42504653, 2),
)

UNREACHED = {}


def _k(name, n=25):
    """the number of this call of the routine's test, modulo n: the 25 calls take the cases in turn"""
    c = COUNTS.get(name, 0)
    COUNTS[name] = c + 1
    return c % n


def _state(t, first=None):
    """the library's state: 0xD00 bytes of junk with its first word (the PCM ports' base) and the callback (+0xC88)
    zero, and its sound memory base (+0x9C) random; sd_state points at it. Returns the state's address."""
    st = t.buf(0xD00)
    base = t.u32(0x10000, 0x7FFFFFFF) if first is None else first
    struct.pack_into('<I', t.mem, st - ARENA, base & M)
    struct.pack_into('<I', t.mem, st - ARENA + 0x9C, t.u32(0x10000, M))
    struct.pack_into('<I', t.mem, st - ARENA + 0xC88, 0)
    t.poke32(STATE, st)
    return st


def _no_state(t):
    t.poke32(STATE, 0)


def _cmd(t, ret):
    """the host command queue: its 20 bytes noted, then ret (the queue's error)"""
    return _Calls(t).replace(CMD_QUEUE, 'b20', ret, 1)


def _copy(t):
    """the sound memory's copy routine: the source word noted (4 bytes), the destination and the count, then a
    and b; it writes nothing here"""
    return _Calls(t).replace(COPY, 'b4piiii', 0, 2)


def _alloc_args(t, k):
    """a bank type, a bank number (a case of CASES), the sound memory address and size"""
    bank_type, bank_num = CASES[k]
    return [bank_type, bank_num, t.u32(0, M), t.u32(0, M)]


# ---------------------------------------------------------------- the FX program, the master volume, the pan mode

def sdSndClearFxPrg(t):
    k = _k('sdSndClearFxPrg')
    t.ret = 'r0'
    if k % 4 == 0:
        _no_state(t)
        _cmd(t, 0)
    else:
        _state(t)
        _cmd(t, (0, 0, BUF_FULL)[k % 3])
    return []


def sdSndSetFxPrg(t):
    k = _k('sdSndSetFxPrg')
    t.ret = 'r0'
    if k % 5 == 0:
        _no_state(t)
    else:
        _state(t)
    # the program and the output numbers: 0 (in range), a negative one (out of range) and the rest up to 127
    prg = (t.u32(128, 255) if k % 7 == 1 else 0 if k % 7 == 2 else t.u32(0, 127))
    out = (t.u32(128, 255) if k % 7 == 3 else 0 if k % 7 == 4 else t.u32(0, 127))
    _cmd(t, (0, 0, BUF_FULL)[k % 3])
    return [prg, out]


def sdSndSetMasterVol(t):
    k = _k('sdSndSetMasterVol')
    t.ret = 'r0'
    if k % 4 == 0:
        _no_state(t)
    else:
        _state(t)
    _cmd(t, (0, 0, BUF_FULL)[k % 3])
    return [t.u32(0, 255)]


def sdSndSetPanMode(t):
    k = _k('sdSndSetPanMode')
    t.ret = 'r0'
    if k % 5 == 0:
        _no_state(t)
    else:
        _state(t)
    _cmd(t, (0, 0, BUSY)[k % 3])
    # mono (0), stereo (1), and three that are out of range
    return [(0, 1, 2, M, 1, 0, 7)[k % 7]]


def sdSndStopAll(t):
    k = _k('sdSndStopAll')
    t.ret = 'r0'
    if k % 4 == 0:
        _no_state(t)
    else:
        _state(t)
    _cmd(t, (0, 0, BUSY)[k % 3])
    _Calls(t).replace(PSTM_STOP, 'p', 0, 4)        # each PCM stream port's stop: its work's address noted
    return []


# ---------------------------------------------------------------- the sound memory

def sdSndMemClear(t):
    k = _k('sdSndMemClear')
    t.ret = 'r0'
    _copy(t)
    # the size in bytes, positive and negative (the count is the size rounded up to a word, over 4)
    size = t.u32(0, 0x1000) if k % 2 == 0 else (-t.u32(0, 0x1000)) & M
    return [t.u32(0, M), size]


def sdSndMemWriteWord(t):
    k = _k('sdSndMemWriteWord')
    t.ret = 'r0'
    _copy(t)
    r = k % 5
    if r == 0:                                    # below 0x800000, aligned: written
        addr = t.u32(0, 0x7FFFFF) & ~3
    elif r == 1:                                  # not a multiple of 4: the address error
        addr = (t.u32(0, 0x7FFFFF) & ~3) | t.u32(1, 3)
    elif r == 2:                                  # 0x800000 and up: not written
        addr = t.u32(0x800000, M) & ~3
    elif r == 3:                                  # negative (below 0x800000 as signed): written
        addr = t.u32(0x80000000, M) & ~3
    else:
        addr = 0x7FFFFC
    return [addr, t.u32(0, M)]


# ---------------------------------------------------------------- the bank tables of the sound memory

def sdSndMemBlockAllocate(t):
    k = _k('sdSndMemBlockAllocate')
    t.ret = 'r0'
    if k == 12:
        _no_state(t)
    else:
        _state(t)
    _copy(t)
    return _alloc_args(t, k)


def sdSndMemAllocateBank(t):
    k = _k('sdSndMemAllocateBank')
    t.ret = 'r0'
    if k == 12:
        _no_state(t)
    else:
        _state(t)
    _copy(t)
    return _alloc_args(t, k)


def sdSndMemBlockGetMap(t):
    k = _k('sdSndMemBlockGetMap')
    t.ret = 'r0'
    if k == 12:
        _no_state(t)
    else:
        _state(t)
    bank_type, bank_num, _, _ = _alloc_args(t, k)
    # the output words: a null pointer for one call (the error), a null size for another
    ptr = 0 if k == 4 else t.buf(4)
    sz = 0 if k == 20 else t.buf(4)
    return [bank_type, bank_num, ptr, sz]
