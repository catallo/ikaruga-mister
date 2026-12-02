"""tests for match/src/sd_h_pstm_stop.c (tools/difftest.py; match/GUIDE.md says how they are written).

A PCM stream port's stop. The library's state (sd_state, 8C12E430) has its port table at +4 (sixteen records of 0x2A0
bytes: the slot count at +9 and the slot numbers at +0x21C, the work's count at +8, the sound memory flag at +0x264, and
the stop arrays at +0x228, +0x238, +0x248 set at random). The handle is a work whose first byte is the port number.
The host command queue (FUN_8c05eb6c: it notes the 8 bytes of the command), the sound memory's stop (sdPstmOnMemStop) and
the error trap are recorders (model.py's _Calls); sdPstmStop's call of sdPstmStopWrk is a recorder too (its own test
runs it). The path is chosen by the call's number (_k): no state, a null handle, no slot (the work is stopped), slots
with every command accepted, a refusal at the first command, and the sound memory's port (+0x264 is 1)."""
import struct

from common import ARENA
from model import _Calls

M = 0xFFFFFFFF
STATE = 0x8C12E430
SYS_ERR = 0x8C064510
CMD_QUEUE = 0x8C05EB6C
PSTM_STOP_WRK = 0x8C062BC4
ON_MEM_STOP = 0x8C061F2C
COUNTS = {}

# the callees as recorders: the queue's command (8 bytes: a word and the slot), the work's stop, the sound memory's stop
# (its argument, the handle, by value), and the error trap
SIGS = {'FUN_8c05eb6c': 'b8>i', 'sdPstmStopWrk': 'p>i', 'sdPstmOnMemStop': 'p', 'sdSysErrTrap': 'ii'}

# the instructions no run here reaches, with the reason (match/GUIDE.md)
UNREACHED = {}

BUSY = 0x0B000003


def _k(name, n=25):
    """the number of this call of the routine's test, modulo n"""
    c = COUNTS.get(name, 0)
    COUNTS[name] = c + 1
    return c % n


def _records(t):
    """the port table: sixteen records (0x2A0 bytes): the slot count (+9, -1 to 6), the work's count (+8, -1 to 4), the
    sound memory flag (+0x264, 0 or 1) and the stop arrays set at random"""
    base = t.buf(16 * 0x2A0)
    o = base - ARENA
    for p in range(16):
        r = o + p * 0x2A0
        t.mem[r + 9] = t.rng.choice((0xFF, 0, 1, 2, 3, 4, 5, 6)) & 0xFF
        t.mem[r + 8] = t.rng.choice((0xFF, 0, 1, 2, 3, 4)) & 0xFF
        struct.pack_into('<i', t.mem, r + 0x264, t.rng.choice((0, 1, 1, 2)))
        for i in range(8):
            t.mem[r + 0x21C + i] = t.rng.randrange(0, 16)     # the library's slot numbers (the first eight, below the stop arrays)
        for i in range(4):
            for off in (0x228, 0x238, 0x248):
                struct.pack_into('<I', t.mem, r + off + 4 * i, t.rng.getrandbits(32))
    return base


def _state(t):
    """the library's state: 0xD00 bytes of junk, its port table at +4"""
    st = t.buf(0xD00)
    t.poke32(STATE, st)
    struct.pack_into('<I', t.mem, st - ARENA + 4, _records(t) & M)
    return st


def _handle(t, port):
    """a handle: a work (0x70 bytes) whose first byte is the port number"""
    h = t.buf(0x70)
    t.mem[h - ARENA] = port & 0xFF
    return h


def _recorders(t, queue_ret, stop_ret=None):
    """the queue and the trap are recorders; sdPstmStopWrk too, unless it is the routine under test (stop_ret None)"""
    c = _Calls(t)
    c.replace(CMD_QUEUE, 'b8>i', queue_ret, 1)
    if stop_ret is not None:
        c.replace(PSTM_STOP_WRK, 'p>i', stop_ret, 2)
    c.replace(ON_MEM_STOP, 'p', 0, 3)
    c.replace(SYS_ERR, 'ii', 0, 4)


def sdPstmStop(t):
    k = _k('sdPstmStop')
    t.ret = 'r0'
    if k % 5 == 0:
        t.poke32(STATE, 0)
        _recorders(t, 0, 0)
        return [_handle(t, t.u32(0, 15))]
    if k % 5 == 1:
        _state(t)
        _recorders(t, 0, 0)
        return [0]
    _state(t)
    h = _handle(t, t.u32(0, 15))
    # the port's count is the number of commands: a refusal at the first one for one call in five
    _recorders(t, BUSY if k % 5 == 4 else 0, 0)
    return [h]


def sdPstmStopWrk(t):
    k = _k('sdPstmStopWrk')
    t.ret = 'r0'
    _recorders(t, 0, None)
    if k % 4 == 0:
        t.poke32(STATE, 0)
        return [_handle(t, t.u32(0, 15))]
    if k % 4 == 1:
        _state(t)
        return [0]
    _state(t)
    return [_handle(t, t.u32(0, 15))]
