"""tests for match/src/sd_f_shot_get.c (tools/difftest.py; match/GUIDE.md says how they are written).

The one-shot port readers read the port's record in the sound memory through the library's helpers. The sound memory's
word reads (FUN_8c064170, FUN_8c06409c) are recorders (model.py's _Calls): each notes the address it is asked for and
writes the test's word at its destination, so the helpers that call them (FUN_8c0640ec, FUN_8c064128, FUN_8c0641c0)
and the readers run as the game's code. sdSysErrTrap (8C064510) is a recorder. The library's state (sd_state, 8C12E430)
is junk, with the driver table's base (+0x94) set to an address below 0x800000 when read as signed; the handle is a
junk record with its port number and its four flag fields set (zero or not). The path is chosen by the call's number."""
import struct

from common import ARENA
from model import _Calls

M = 0xFFFFFFFF
STATE = 0x8C12E430
SYS_ERR = 0x8C064510
WORD_READ, WORD_READ_DIRECT = 0x8C064170, 0x8C06409C
BASE = 0x8CB00000           # the driver table's address (+0x94): read as negative, so the helpers' test passes
COUNTS = {}

# the instructions no run here reaches, with the reason (match/GUIDE.md)
UNREACHED = {}


def _k(name, n=25):
    """the number of this call of the routine's test, modulo n"""
    c = COUNTS.get(name, 0)
    COUNTS[name] = c + 1
    return c % n


def _state(t):
    """the library's state: junk, with the driver table's base at +0x94 and sd_state pointed at it"""
    st = t.buf(0xD00)
    struct.pack_into('<I', t.mem, st - ARENA + 0x94, BASE)
    t.poke32(STATE, st)
    return st


def _handle(t):
    """a port's handle: its record junk, the port's number (byte 0) and its four flag fields zero or not"""
    h = t.buf(0x80)
    o = h - ARENA
    t.mem[o] = t.rng.randint(0, 255)
    for off in (0x44, 0x48, 0x5C, 0x60):
        struct.pack_into('<I', t.mem, o + off, t.rng.choice((0, 1, 0x1234)))
    return h


def _readers(t):
    """the sound memory's word reads replaced by recorders: each notes its address and writes the test's word at the
    destination it is given (the helpers copy the byte or halfword they want out of it)"""
    w = t.u32(0, M)
    for tag, addr in ((4, WORD_READ), (5, WORD_READ_DIRECT)):
        c = _Calls(t)
        c.replace(addr, 'i-', 0, tag, put=((1, [w]),))


def _trap(t):
    c = _Calls(t)
    c.replace(SYS_ERR, 'ii', 0, 1)


def _out(t):
    return t.buf(8)


def sdShotGetCurAdr(t):
    k = _k('sdShotGetCurAdr')
    t.ret = 'r0'
    _trap(t)
    case = k % 4
    h = _handle(t)
    if case == 0:
        t.poke32(STATE, 0)
        return [h, _out(t)]
    if case == 1:
        _state(t)
        return [0, _out(t)]
    _state(t)
    if case == 2:
        return [h, 0]           # no error: the value is not written
    return [h, _out(t)]


def sdShotGetDrctLev(t):
    return _field_getter(t, 'sdShotGetDrctLev', ptr_check=True)


def sdShotGetFxInLev(t):
    return _field_getter(t, 'sdShotGetFxInLev', ptr_check=True)


def sdShotGetPan(t):
    return _field_getter(t, 'sdShotGetPan', ptr_check=True)


def sdShotGetPitch(t):
    return _field_getter(t, 'sdShotGetPitch', ptr_check=True)


def sdShotGetVol(t):
    return _field_getter(t, 'sdShotGetVol', ptr_check=False)


def _field_getter(t, name, ptr_check):
    """a reader of one byte or halfword with the output pointer checked (ptr_check) or not: no state, a null handle,
    a null output (checked), the field read"""
    k = _k(name)
    t.ret = 'r0'
    _trap(t)
    _readers(t)
    h = _handle(t)
    n = 4 if ptr_check else 3
    case = k % n
    if case == 0:
        t.poke32(STATE, 0)
        return [h, _out(t)]
    if case == 1:
        _state(t)
        return [0, _out(t)]
    _state(t)
    if ptr_check and case == 2:
        return [h, 0]
    return [h, _out(t)]


def sdShotGetErr(t):
    k = _k('sdShotGetErr')
    t.ret = 'r0'
    _trap(t)
    _readers(t)
    h = _handle(t)
    case = k % 6
    if case == 0:
        t.poke32(STATE, 0)
        return [h, _out(t)]
    _state(t)
    if case == 1:
        return [0, _out(t)]
    if case == 2:
        return [M, _out(t)]
    if case == 3:
        return [h, 0]
    if case == 4:
        return [h, M]
    return [h, _out(t)]


def sdShotGetFlg(t):
    k = _k('sdShotGetFlg')
    t.ret = 'r0'
    _trap(t)
    _readers(t)
    h = _handle(t)
    case = k % 4
    if case == 0:
        t.poke32(STATE, 0)
        return [h, _out(t)]
    _state(t)
    if case == 1:
        return [0, _out(t)]
    if case == 2:
        return [h, 0]
    return [h, _out(t)]


def sdShotGetTotalSmpFrame(t):
    k = _k('sdShotGetTotalSmpFrame')
    t.ret = 'r0'
    _trap(t)
    _readers(t)
    h = _handle(t)
    case = k % 3
    if case == 0:
        t.poke32(STATE, 0)
        return [h, _out(t)]
    if case == 1:
        _state(t)
        return [0, _out(t)]
    _state(t)
    return [h, _out(t)]
