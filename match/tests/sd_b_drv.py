"""tests for match/src/sd_b_drv.c (tools/difftest.py; match/GUIDE.md says how they are written).

The library's state (sd_state, 8C12E430) is built in the test's memory: its port table (+4) is three PSTM ports (their
slots, the count at +9, the slot numbers at +0x21C). The command queue (FUN_8c05eb6c) and the error trap (sdSysErrTrap)
are recorders (model.py's _Calls): the queue notes the 20 bytes of each command and returns what the test chooses, so
the set routines' commands are compared, and the loops over a port's slots, the error that stops the pitch loop, and
the error paths are all taken across the 25 calls. Each routine's path is chosen by the call's number (_k): the state
(missing or set up), the handle (a port or a byte, or null), the queue's result (0 or an error), the pitch (in range or
not)."""
import struct

from common import ARENA
from model import _Calls

M = 0xFFFFFFFF
STATE = 0x8C12E430
SYS_ERR = 0x8C064510
CMD_QUEUE = 0x8C05EB6C
PORT_SZ = 0x2A0
COUNTS = {}

UNREACHED = {}

SIGS = {'FUN_8c05eb6c': 'b20>i'}


def _k(name, n=25):
    """the number of this call of the routine's test, modulo n"""
    c = COUNTS.get(name, 0)
    COUNTS[name] = c + 1
    return c % n


def _begin(t, name):
    """the routine's error trap and command queue are recorders; the call's number (k) and the queue's result for it"""
    t.ret = 'r0'
    c = _Calls(t)
    c.replace(SYS_ERR, '-i', 0, 1)
    k = _k(name)
    ret = 0xA000001 if k % 3 == 2 else 0
    c.replace(CMD_QUEUE, 'b20', ret, 2)
    return k


def _state(t, k, ports=None):
    """the library's state (set up, or missing on every 6th call), with its port table at +4"""
    if k % 6 == 5:
        t.poke32(STATE, 0)
        return None
    st = t.buf(0xD00)
    if ports is not None:
        struct.pack_into('<I', t.mem, st - ARENA + 4, ports & M)
    t.poke32(STATE, st)
    return st


def _ports(t):
    """three PSTM ports: 0 with no slots, 1 with three slots, 2 with two slots; the slot numbers are the library's"""
    buf = bytearray(PORT_SZ * 3)
    counts = (0, 3, 2)
    slots = ((), (5, 9, 12), (7, 1))
    for p in range(3):
        base = p * PORT_SZ
        buf[base + 9] = counts[p]
        for i, s in enumerate(slots[p]):
            buf[base + 0x21C + i] = s
    return t.bytes(bytes(buf))


def _byte_handle(t, k):
    """a MIDI or one-shot handle: a byte in memory, or null on every 7th call"""
    if k % 7 == 6:
        return 0
    return t.bytes(bytes([t.rng.randrange(256)]))


def _port_handle(t, k):
    """a PSTM handle: the index of one of the three ports, or null on every 7th call"""
    if k % 7 == 6:
        return 0
    return t.bytes(bytes([k % 3]))


def _slot(k):
    """the slot the call picks: all of them (-1) or one of the three"""
    return M if k % 4 == 0 else (k % 3)


def _pitch(t, k):
    """a pitch in range, or past either end of -0x18FF to 0x18FF"""
    if k % 5 == 4:
        return t.rng.choice((0x1900, -0x1900, 0x7FFF, -0x8000))
    return t.rng.randint(-0x18FF, 0x18FF) & M


# ---------------------------------------------------------------- MIDI (the handle is one byte)

def sdDrvMidiSeqSetSpeed(t):
    k = _begin(t, 'sdDrvMidiSeqSetSpeed')
    _state(t, k)
    return [_byte_handle(t, k), t.u32(0, M)]


def sdDrvMidiSetPan(t):
    k = _begin(t, 'sdDrvMidiSetPan')
    _state(t, k)
    return [_byte_handle(t, k), t.u32(0, M)]


def sdDrvMidiSetPitch(t):
    k = _begin(t, 'sdDrvMidiSetPitch')
    _state(t, k)
    return [_byte_handle(t, k), _pitch(t, k)]


def sdDrvMidiSetVol(t):
    k = _begin(t, 'sdDrvMidiSetVol')
    _state(t, k)
    return [_byte_handle(t, k), t.u32(0, M)]


# ---------------------------------------------------------------- PSTM (the handle is an index into the port table)

def sdDrvPstmSetPan(t):
    k = _begin(t, 'sdDrvPstmSetPan')
    _state(t, k, _ports(t))
    return [_port_handle(t, k), _slot(k), t.u32(0, M)]


def sdDrvPstmSetPitch(t):
    k = _begin(t, 'sdDrvPstmSetPitch')
    _state(t, k, _ports(t))
    return [_port_handle(t, k), _slot(k), _pitch(t, k)]


def sdDrvPstmSetVol(t):
    k = _begin(t, 'sdDrvPstmSetVol')
    _state(t, k, _ports(t))
    return [_port_handle(t, k), _slot(k), t.u32(0, M)]


# ---------------------------------------------------------------- one-shot

def sdDrvShotSetPan(t):
    k = _begin(t, 'sdDrvShotSetPan')
    _state(t, k)
    return [_byte_handle(t, k), t.u32(0, M)]


def sdDrvShotSetPitch(t):
    k = _begin(t, 'sdDrvShotSetPitch')
    _state(t, k)
    return [_byte_handle(t, k), _pitch(t, k)]


def sdDrvShotSetVol(t):
    k = _begin(t, 'sdDrvShotSetVol')
    _state(t, k)
    return [_byte_handle(t, k), t.u32(0, M)]
