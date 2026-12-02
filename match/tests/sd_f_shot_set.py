"""tests for match/src/sd_f_shot_set.c (tools/difftest.py; match/GUIDE.md says how they are written).

The library's state (sd_state, 8C12E430) is junk with a pointer to it set; the port handle is a junk record. The host
command queue (FUN_8c05eb6c, 8C05EB6C) and sdSysErrTrap (8C064510) are recorders (model.py's _Calls): the queue's
command is noted as the 8 bytes it points to, and the queue returns what the test chooses. Everything else runs as
the game's code in both runs. The path is chosen by the call's number (_k): no state, a null handle, then the
settings given, with the queue done or refused."""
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
    """the library's state: 0xD00 bytes of junk (only its address matters to these routines)"""
    st = t.buf(0xD00)
    t.poke32(STATE, st)
    return st


def _trap(t):
    """sdSysErrTrap replaced by a recorder: the routine (the literal, ours passes the game's) and the error noted"""
    c = _Calls(t)
    c.replace(SYS_ERR, 'ii', 0, 1)
    return c


def _queue(t, ret, tag):
    """the host command queue replaced by a recorder: the command's 8 bytes noted, the queue's return"""
    c = _Calls(t)
    c.replace(CMD_QUEUE, 'b8>i', ret, tag)
    return c


def sdShotSetFxInLev(t):
    k = _k('sdShotSetFxInLev')
    t.ret = 'r0'
    _trap(t)
    fx = (-128, -1, 0, 127, None)[k % 5]
    fx = t.u32(0, M) if fx is None else fx & M
    case = k % 6
    if case == 0:
        t.poke32(STATE, 0)
        return [t.buf(0x20), fx]
    if case == 1:
        _state(t)
        return [0, fx]
    _state(t)
    _queue(t, (0, 0x0A000001)[k // 6 % 2], 2)
    return [t.buf(0x20), fx]


def sdShotSetReleaseMode(t):
    k = _k('sdShotSetReleaseMode')
    t.ret = 'r0'
    _trap(t)
    mode = (1, 0, 2, M, 5, 1)[k % 6]
    if k % 7 == 3:
        t.poke32(STATE, 0)
        return [t.buf(0x80), mode]
    _state(t)
    if k % 9 == 4:
        return [0, mode]
    return [t.buf(0x80), mode]
