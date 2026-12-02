"""tests for match/src/sd_g_pstm_reset.c (tools/difftest.py; match/GUIDE.md says how they are written).

The library's state (sd_state, 8C12E430) is junk with its port table (+4) pointing at 16 junk stream records, and the
stream's handle is a work block whose first byte is the stream's number. The host command queue (FUN_8c05eb6c, which
copies the 20 bytes of the command it is given) is a recorder (model.py's _Calls) that logs them and returns what the
test chooses. sdPstmResetPrmWrk runs as the game's code in both runs (and sdPstmResetPrm calls it), with the game's
memcpy for the default parameters, and sdSysErrTrap records the error."""
import struct

from common import ARENA
from model import _Calls

M = 0xFFFFFFFF
STATE = 0x8C12E430
CMD_QUEUE = 0x8C05EB6C
COUNTS = {}

# the queue's error the recorders return: the buffer full
BUF_FULL = 0x0A000001

# the instructions no run here reaches, with the reason (match/GUIDE.md)
UNREACHED = {}


def _k(name, n=25):
    """the number of this call of the routine's test, modulo n"""
    c = COUNTS.get(name, 0)
    COUNTS[name] = c + 1
    return c % n


def _state(t, slot_bytes=None):
    """the state: junk, with the port table at +4 (16 records of 0x2A0 bytes, junk except the slot bytes of the
    stream given: slot_bytes, four of them, at +0x21C, or None for junk). Returns the table's address."""
    tab = t.buf(0x2A00)
    st = t.buf(0xD00)
    t.poke32(STATE, st)
    struct.pack_into('<I', t.mem, st - ARENA + 4, tab)
    struct.pack_into('<I', t.mem, st - ARENA + 0xC88, 0)    # the error callback: none (the trap only records)
    return tab


def _handle(t, idx):
    """a stream's handle: a work block whose first byte is its number"""
    h = t.buf(0x70)
    t.mem[h - ARENA] = idx & 0xFF
    return h


def _slots(t, tab, idx, slots):
    """the stream's four slot bytes (driver slot numbers; a negative one is no slot)"""
    struct.pack_into('<4B', t.mem, tab - ARENA + idx * 0x2A0 + 0x21C, *slots)


def _cmd(t, ret):
    """the host command queue: its 20 bytes noted, then ret (the queue's error)"""
    return _Calls(t).replace(CMD_QUEUE, 'b20', ret, 1)


def _slot_choice(t):
    """a stream's four slot bytes: numbers, or none (0xFF)"""
    return [t.rng.choice((0, 1, 2, 3, 0x7F, 0xFF)) for _ in range(4)]


# ---------------------------------------------------------------- sdPstmResetPrmWrk: the defaults of a slot

def sdPstmResetPrmWrk(t):
    k = _k('sdPstmResetPrmWrk')
    t.ret = 'r0'
    tab = _state(t)
    if k % 8 == 0:
        t.poke32(STATE, 0)                              # no state
        return [t.buf(0x70), t.u32(0, 3)]
    if k % 8 == 1:
        return [0, t.u32(0, 3)]                         # a null handle
    idx = t.u32(0, 15)
    slot = (M, 0, 1, 2, 3, 4, 0x80000000)[k % 7]     # every slot, each slot, and slots that are none
    return [_handle(t, idx), slot]


def sdPstmResetPrm(t):
    k = _k('sdPstmResetPrm')
    t.ret = 'r0'
    tab = _state(t)
    _cmd(t, (0, 0, BUF_FULL, 0)[k % 4])               # the queue: the first commands are queued, one fails
    if k % 9 == 0:
        t.poke32(STATE, 0)                              # no state
        return [t.buf(0x70), 0xFF]
    if k % 9 == 1:
        return [0, 0xFF]                                # a null handle
    idx = t.u32(0, 15)
    _slots(t, tab, idx, _slot_choice(t))
    slot = (0xFF, 0, 1, 2, 3, 5)[k % 6]                  # every slot, one slot, one slot not used
    return [_handle(t, idx), slot]
