"""tests for match/src/sd_h_shot_close.c (tools/difftest.py; match/GUIDE.md says how they are written).

sdShotClose and sdShotCloseAll. The library's state (sd_state, 8C12E430) is junk with its count of open one-shot ports
(+0x38, a byte) set, and, for sdShotCloseAll, its first word points at the port table (sixty-four ports 0x70 bytes apart
from +0x460, each with its in-use flag at +0x4CC, set at random). The port's stop (sdShotStop), its parameters' reset
(sdShotResetPrm), its module's close (sdModuleClose), the error trap, and sdShotClose itself (for sdShotCloseAll) are
recorders (model.py's _Calls) that log their arguments and return what the test chooses. The path is chosen by the call's
number (_k): no state, a null handle, the module refused, the port closed (the count goes down, through zero too), and,
for the close of all, nothing in use, every port closed, and a refusal at the first one."""
import struct

from common import ARENA
from model import _Calls

M = 0xFFFFFFFF
STATE = 0x8C12E430
SYS_ERR = 0x8C064510
SHOT_STOP, SHOT_RESET, MODULE_CLOSE, SHOT_CLOSE = 0x8C063C24, 0x8C063760, 0x8C06158C, 0x8C062E84
COUNTS = {}

# the callees as recorders: the port's handle (a pointer, by value) and what each gives back
SIGS = {'sdShotStop': 'p>i', 'sdShotResetPrm': 'p>i', 'sdModuleClose': 'p>i', 'sdShotClose': 'p>i',
        'sdSysErrTrap': 'ii'}

# the instructions no run here reaches, with the reason (match/GUIDE.md)
UNREACHED = {}

BUSY = 0x0B000003


def _k(name, n=25):
    """the number of this call of the routine's test, modulo n"""
    c = COUNTS.get(name, 0)
    COUNTS[name] = c + 1
    return c % n


def _state(t):
    """the library's state: 0xD00 bytes of junk, its count of open ports (+0x38) a byte at random"""
    st = t.buf(0xD00)
    t.poke32(STATE, st)
    t.mem[st - ARENA + 0x38] = t.u32(0, 255)
    return st


def _table(t, st):
    """the one-shot port table: the state's first word points at it (0x2100 bytes), its sixty-four in-use flags random"""
    base = t.buf(0x2100)
    struct.pack_into('<I', t.mem, st - ARENA, base & M)
    for off in range(0, 0x1C00, 0x70):
        struct.pack_into('<I', t.mem, base - ARENA + 0x4CC + off, t.u32(0, 1))
    # the flag just past the table is set: the loop must not look at it
    struct.pack_into('<I', t.mem, base - ARENA + 0x4CC + 0x1C00, 1)
    return base


def _handle(t):
    """a port's handle: a junk record"""
    return t.buf(0x80)


def _trap(t):
    c = _Calls(t)
    c.replace(SYS_ERR, 'ii', 0, 1)


def sdShotClose(t):
    k = _k('sdShotClose')
    t.ret = 'r0'
    _trap(t)
    c = _Calls(t)
    c.replace(SHOT_STOP, 'p>i', 0, 2)
    c.replace(SHOT_RESET, 'p>i', 0, 3)
    c.replace(MODULE_CLOSE, 'p>i', BUSY if k % 5 == 2 else 0, 4)
    path = k % 5
    if path == 0:
        t.poke32(STATE, 0)
        return [_handle(t)]
    _state(t)
    if path == 1:
        return [0]
    return [_handle(t)]


def sdShotCloseAll(t):
    k = _k('sdShotCloseAll')
    t.ret = 'r0'
    _trap(t)
    if k % 4 == 0:
        t.poke32(STATE, 0)
        _Calls(t).replace(SHOT_CLOSE, 'p>i', 0, 5)
        return []
    st = _state(t)
    _table(t, st)
    if k % 4 == 1:
        # nothing in use: no port closed
        for off in range(0, 0x1C00, 0x70):
            struct.pack_into('<I', t.mem, struct.unpack_from('<I', t.mem, st - ARENA)[0] - ARENA + 0x4CC + off, 0)
    _Calls(t).replace(SHOT_CLOSE, 'p>i', BUSY if k % 4 == 3 else 0, 5)
    return []
