"""tests for match/src/sd_g_pstm_play.c (tools/difftest.py; match/GUIDE.md says how they are written).

sdPstmPlay reads a stream's record (the library's port table, sd_state +4, its handle's number as the index) and queues
the play command for each of its slots: the host command queue (FUN_8c05eb6c, which copies the 20 bytes of the command)
is a recorder (model.py's _Calls) that logs them and returns what the test chooses. sdPstmCalcHzToBaseNote runs as the
game's code, with the game's log10 (FUN_8c074e68) in both runs. sdSysErrTrap records the error (the state's error
callback at +0xC88 is zero)."""
import struct

from common import ARENA
from model import _Calls

M = 0xFFFFFFFF
STATE = 0x8C12E430
CMD_QUEUE = 0x8C05EB6C
COUNTS = {}

# the queue's errors the recorders return: the buffer full
BUF_FULL = 0x0A000001

# the instructions no run here reaches, with the reason (match/GUIDE.md)
UNREACHED = {}


def _k(name, n=25):
    """the number of this call of the routine's test, modulo n"""
    c = COUNTS.get(name, 0)
    COUNTS[name] = c + 1
    return c % n


def _state(t):
    """the library's state: junk, with the port table at +4 (sixteen records of 0x2A0 bytes, junk) and the error callback
    (+0xC88) zero. Returns the table's address."""
    tab = t.buf(0x2A00)
    st = t.buf(0xD00)
    t.poke32(STATE, st)
    struct.pack_into('<I', t.mem, st - ARENA + 4, tab)
    struct.pack_into('<I', t.mem, st - ARENA + 0xC88, 0)
    return tab


def _handle(t, idx):
    """a stream's handle: a work block whose first byte is its number"""
    h = t.buf(0x70)
    t.mem[h - ARENA] = idx & 0xFF
    return h


def _port(t, tab, idx, num, pitches):
    """a stream's record: its slot count (+9) and its four pitches (+0x20C, -1 for none)"""
    o = tab - ARENA + idx * 0x2A0
    t.mem[o + 9] = num & 0xFF
    struct.pack_into('<4h', t.mem, o + 0x20C, *pitches)


def _cmd(t, ret):
    """the host command queue: its 20 bytes noted, then ret (the queue's error)"""
    return _Calls(t).replace(CMD_QUEUE, 'b20', ret, 1)


# ---------------------------------------------------------------- sdPstmPlay

def sdPstmPlay(t):
    k = _k('sdPstmPlay')
    t.ret = 'r0'
    tab = _state(t)
    _cmd(t, (0, 0, BUF_FULL)[k % 3])
    hz = t.u32(0, 0xFFFF)
    if k % 9 == 0:
        t.poke32(STATE, 0)                              # no state
        return [_handle(t, 0), (0, 1, 2)[k % 3], hz]
    if k % 9 == 1:
        return [0, (0, 1, 2)[k % 3], hz]                # a null handle
    idx = t.u32(0, 15)
    num = (1, 2, 3, 4, 0, 5)[k % 6]                     # slots: some, four, none, and more than four
    pitches = [-1 if t.rng.random() < 0.4 else t.rng.randrange(-32768, 32768) for _ in range(4)]
    _port(t, tab, idx, num, pitches)
    mode = (0, 1, 2, 3)[k % 4]                          # the three modes, and one that is not
    return [_handle(t, idx), mode, hz]


# ---------------------------------------------------------------- sdPstmCalcHzToBaseNote

def sdPstmCalcHzToBaseNote(t):
    k = _k('sdPstmCalcHzToBaseNote')
    t.ret = 'r0'
    _state(t)
    # the frequency: 1 to 65535 (the stream's 16 bits), zero now and then (the log of an infinite ratio: the note's sum
    # wraps negative), and about 1538600 to 1538900 now and then (a note of -383: the wrap's last byte, with its +255)
    if k % 7 == 6:
        hz = t.f(0.0, 0.0)
    elif k % 7 == 5:
        hz = t.f(1538600.0, 1538900.0)
    else:
        hz = t.f(1.0, 65535.0)
    return [t.buf(4), t.buf(4), hz]
