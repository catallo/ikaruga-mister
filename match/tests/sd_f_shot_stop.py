"""tests for match/src/sd_f_shot_stop.c (tools/difftest.py; match/GUIDE.md says how they are written).

sdShotStop and sdShotStopAll stage a host command (8C12E960, 8C12E974) and queue it: FUN_8c05eb6c (8C05EB6C) is a recorder
(model.py's _Calls) that notes the command's bytes and returns what the test chooses; sdSysErrTrap (8C064510) is a
recorder too. The library's state (sd_state, 8C12E430) is junk with a pointer to it set. The port handle is a junk
record with its port number and its release mode (+0x68) set by the test. The path is chosen by the call's number."""
import struct

from common import ARENA
from model import _Calls

M = 0xFFFFFFFF
STATE = 0x8C12E430
SYS_ERR = 0x8C064510
CMD_QUEUE = 0x8C05EB6C
COUNTS = {}

# the instructions no run here reaches, with the reason (match/GUIDE.md)
UNREACHED = {}


def _k(name, n=25):
    """the number of this call of the routine's test, modulo n"""
    c = COUNTS.get(name, 0)
    COUNTS[name] = c + 1
    return c % n


def _state(t):
    """the library's state: 0xD00 bytes of junk (only its address matters to the stop)"""
    st = t.buf(0xD00)
    t.poke32(STATE, st)
    return st


def _handle(t, release):
    """a port's handle: its record junk, the port's number (byte 0) and its release mode (+0x68)"""
    h = t.buf(0x80)
    o = h - ARENA
    t.mem[o] = t.rng.randint(0, 255)
    struct.pack_into('<I', t.mem, o + 0x68, release & M)
    return h


def _queue(t, ret, tag, n):
    """the host command queue replaced by a recorder: the command's n bytes noted, the queue's return"""
    c = _Calls(t)
    c.replace(CMD_QUEUE, 'b%d>i' % n, ret, tag)


def _trap(t):
    c = _Calls(t)
    c.replace(SYS_ERR, 'ii', 0, 1)


def sdShotStop(t):
    k = _k('sdShotStop')
    t.ret = 'r0'
    _trap(t)
    release = (0, 1, 2, M)[k % 4]
    case = k % 5
    if case == 0:
        t.poke32(STATE, 0)
        return [_handle(t, release)]
    if case == 1:
        _state(t)
        return [0]
    _state(t)
    h = _handle(t, release)
    _queue(t, 0 if case == 2 else 0x0B000003, 2, 6)
    return [h]


def sdShotStopAll(t):
    k = _k('sdShotStopAll')
    t.ret = 'r0'
    _trap(t)
    if k % 3 == 0:
        t.poke32(STATE, 0)
        return []
    _state(t)
    _queue(t, 0 if k % 3 == 1 else 0x0A000001, 3, 4)
    return []
