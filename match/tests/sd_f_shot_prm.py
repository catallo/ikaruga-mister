"""tests for match/src/sd_f_shot_prm.c (tools/difftest.py; match/GUIDE.md says how they are written).

sdShotResetPrm stages the host command 0x1E (8C12E938) and queues it (FUN_8c05eb6c, 8C05EB6C: a recorder, model.py's
_Calls, that notes the command's bytes and returns what the test chooses); when it is queued, the port's defaults are
set by sdShotSetDefaultPrm (8C0637C4, run as the game's code: it is ours in the test's other run too). sdSysErrTrap
(8C064510) is a recorder. The library's state (sd_state, 8C12E430) is junk with a pointer to it set; the port handle is a
junk record. The path is chosen by the call's number."""
import struct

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
    """the library's state: 0xD00 bytes of junk (sdShotSetDefaultPrm needs it, and checks it)"""
    st = t.buf(0xD00)
    t.poke32(STATE, st)
    return st


def _trap(t):
    c = _Calls(t)
    c.replace(SYS_ERR, 'ii', 0, 1)


def _queue(t, ret, tag):
    """the host command queue replaced by a recorder: the command's 5 bytes noted, the queue's return"""
    c = _Calls(t)
    c.replace(CMD_QUEUE, 'b5>i', ret, tag)


def sdShotResetPrm(t):
    k = _k('sdShotResetPrm')
    t.ret = 'r0'
    _trap(t)
    h = t.buf(0x80)
    case = k % 4
    if case == 0:
        return [0]
    _state(t)
    if case == 1:
        _queue(t, 0x0A000001, 2)
    elif case == 2:
        _queue(t, 0, 3)
    else:
        # queued, with the library's state not set: the defaults refuse (NO_INIT, through the trap)
        t.poke32(STATE, 0)
        _queue(t, 0, 4)
    return [h]


def sdShotSetDefaultPrm(t):
    k = _k('sdShotSetDefaultPrm')
    t.ret = 'r0'
    _trap(t)
    h = t.buf(0x80)
    case = k % 3
    if case == 0:
        t.poke32(STATE, 0)
        return [h]
    if case == 1:
        _state(t)
        return [0]
    _state(t)
    return [h]
