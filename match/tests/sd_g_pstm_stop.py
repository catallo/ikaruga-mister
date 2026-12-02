"""tests for match/src/sd_g_pstm_stop.c (tools/difftest.py; match/GUIDE.md says how they are written).

The library's state (sd_state, 8C12E430) is junk with its work area (+0: the stream work blocks, 0x2760 bytes) and its
port table (+4: sixteen stream records) pointing at them; its error callback (+0xC88) is zero, so the error trap only
records the error. A stream's handle is its work block, whose first byte is its number. sdPstmStop and sdModuleClose
(the other files' routines) are recorders (model.py's _Calls) that log their arguments and return what the test chooses;
the host command queue (FUN_8c05eb6c) is a recorder too, and sdPstmResetPrm and sdPstmClose's own code run as the game's
in both runs."""
import struct

from common import ARENA
from model import _Calls

M = 0xFFFFFFFF
STATE = 0x8C12E430
CMD_QUEUE = 0x8C05EB6C
STOP, MODULE_CLOSE = 0x8C062B10, 0x8C06158C
COUNTS = {}

# the errors the recorders return: a buffer full (the queue), a bad state (a stop that fails)
BUF_FULL, BAD = 0x0A000001, 0x0A000003

# the instructions no run here reaches, with the reason (match/GUIDE.md)
UNREACHED = {}


def _k(name, n=25):
    """the number of this call of the routine's test, modulo n"""
    c = COUNTS.get(name, 0)
    COUNTS[name] = c + 1
    return c % n


def _state(t):
    """the state: junk, its work area (0x2760 bytes) and port table (0x2A00 bytes) at +0 and +4, the error callback zero.
    Returns (work, table)."""
    work = t.buf(0x2760 + 0x70)              # one block past the sixteen: junk, but an open stream's (see CloseAll)
    tab = t.buf(0x2A00)
    st = t.buf(0xD00)
    t.poke32(STATE, st)
    struct.pack_into('<I', t.mem, st - ARENA, work)
    struct.pack_into('<I', t.mem, st - ARENA + 4, tab)
    struct.pack_into('<I', t.mem, st - ARENA + 0xC88, 0)
    return work, tab


def _handle(t, idx):
    """a stream's handle: a work block whose first byte is its number"""
    h = t.buf(0x70)
    t.mem[h - ARENA] = idx & 0xFF
    return h


def _port(t, tab, idx, num, open_, slots):
    """a stream's record: its slot count (+9), its open count (+8) and its slot bytes (+0x21C)"""
    o = tab - ARENA + idx * 0x2A0
    t.mem[o + 8] = open_ & 0xFF
    t.mem[o + 9] = num & 0xFF
    t.mem[o + 0x21C:o + 0x220] = bytes(slots)


def _calls(t, stop_ret, close_ret):
    """the other files' routines this one calls: sdPstmStop (its argument noted), sdModuleClose (noted), and the queue"""
    c = _Calls(t)
    c.replace(STOP, 'p', stop_ret, 2)
    c.replace(MODULE_CLOSE, 'p', close_ret, 3)
    c.replace(CMD_QUEUE, 'b20', 0, 1)


def _slot_bytes(t):
    """a stream's four slot bytes: a number in the state's table (0 to 15) or none (0xFF)"""
    return [t.rng.choice((0, 1, 2, 3, 15, 0xFF)) for _ in range(4)]


# ---------------------------------------------------------------- sdPstmClose

def sdPstmClose(t):
    k = _k('sdPstmClose')
    t.ret = 'r0'
    work, tab = _state(t)
    _calls(t, (0, 0, 0, BAD, 0)[k % 5], (0, BAD)[k % 3 == 2])
    if k % 8 == 0:
        t.poke32(STATE, 0)                              # no state
        return [_handle(t, 0)]
    if k % 8 == 1:
        return [0]                                      # a null handle
    idx = t.u32(0, 15)
    open_ = (0, 1, 2, 3, 4)[k % 5]
    _port(t, tab, idx, t.u32(0, 4), open_, _slot_bytes(t))
    return [_handle(t, idx)]


# ---------------------------------------------------------------- sdPstmCloseAll

def sdPstmCloseAll(t):
    k = _k('sdPstmCloseAll')
    t.ret = 'r0'
    work, tab = _state(t)
    _calls(t, (0, 0, BAD)[k % 3], (0, BAD)[k % 2])
    if k % 6 == 0:
        t.poke32(STATE, 0)                              # no state
        return []
    for i in range(16):                                 # the work blocks: their numbers, and which are open
        o = work - ARENA + 0x2060 + 0x70 * i
        t.mem[o] = i
        is_open = 1 if (k % 4 == 3 or (k % 4 != 2 and t.rng.random() < 0.5)) else 0   # some call: none open
        struct.pack_into('<I', t.mem, o + 0x6C, is_open)
        _port(t, tab, i, t.u32(0, 4), t.u32(0, 4), _slot_bytes(t))
    # the block past the sixteen (the loop must stop at 0x700): open, so a loop that goes on closes it
    o = work - ARENA + 0x2060 + 0x70 * 16
    t.mem[o] = 3
    struct.pack_into('<I', t.mem, o + 0x6C, 1)
    return []


# ---------------------------------------------------------------- sdPstmOnMemStop

def sdPstmOnMemStop(t):
    k = _k('sdPstmOnMemStop')
    t.ret = 'r0'
    work, tab = _state(t)
    _calls(t, 0, 0)
    if k % 6 == 0:
        t.poke32(STATE, 0)                              # no state
        return [_handle(t, 0)]
    if k % 6 == 1:
        return [0]                                      # a null handle
    idx = t.u32(0, 15)
    _port(t, tab, idx, (0, 1, 2, 3, 4, 2)[k % 6], 0, [0] * 4)
    return [_handle(t, idx)]
