"""tests for match/src/sd_a_drv.c (tools/difftest.py; match/GUIDE.md says how they are written).

The three queries read the AICA's RAM through the game's helpers: FUN_8c064170 (a word), FUN_8c0641c0 (a byte) and
FUN_8c06409c (a word). Those are recorders (_Calls) here: they give the words the test chooses and note what they are
asked for. The library's state (sd_state) and the driver flag (8C12E42C) are set by each call's case (_k): the null
state, the flag at 0 or 2, the success, and for sdDrvCheckExecute a word that is not a branch."""
from model import _Calls

M = 0xFFFFFFFF
STATE = 0x8C12E430
FLAG = 0x8C12E42C
SYS_ERR = 0x8C064510
COUNTS = {}

SIGS = {}
UNREACHED = {}


def _k(name, n=25):
    """the number of this call of the routine's test, modulo n"""
    c = COUNTS.get(name, 0)
    COUNTS[name] = c + 1
    return c % n


def _trap(t):
    """sdSysErrTrap replaced by a recorder: its error code noted (not the routine's own address)"""
    c = _Calls(t)
    c.replace(SYS_ERR, '-i', 0, 1)
    return c


def _state(t, drv_at, drv):
    """the library's state, with the driver pointer drv at drv_at"""
    st = t.buf(0x100)
    t.poke32(STATE, st)
    t.poke32(st + drv_at, drv)
    return st


def _flag(t, k):
    """the driver flag: 1 (running), or 0 or 2 (not) by the case"""
    t.poke32(FLAG, (1, 1, 1, 0, 2)[k % 5])


def sdDrvGetExecCounter(t):
    t.ret = 'r0'
    _trap(t)
    k = _k('sdDrvGetExecCounter')
    count = 0 if k == 0 else t.buf(4)        # a null count (0x7000203), then the state missing (0xD000001)
    if k == 1:
        t.poke32(STATE, 0)
    else:
        _state(t, 0x98, t.buf(0x40))
        _flag(t, k)                         # the flag at 0 or 2 is the other 0xD000001 case
    c = _Calls(t)
    c.replace(0x8C064170, 'pp', 0, 2, put=((1, [t.u32(0, M)]),))
    return [count]


def sdDrvGetInfo(t):
    t.ret = 'r0'
    _trap(t)
    k = _k('sdDrvGetInfo')
    if k == 0:
        t.poke32(STATE, 0)
    else:
        _state(t, 0xA8, t.buf(0x100))
    c = _Calls(t)
    c.replace(0x8C0641C0, 'ip', 0, 2, put=((1, [t.u32(0, M)]),))
    c.replace(0x8C06409C, 'ip', 0, 3, put=((1, [t.u32(0, M)]),))
    return []


def sdDrvCheckExecute(t):
    t.ret = 'r0'
    _trap(t)
    k = _k('sdDrvCheckExecute')
    if k == 0:
        t.poke32(STATE, 0)
    else:
        _state(t, 0, 0)
    _flag(t, k)
    bad = k in (5, 10, 15, 20)
    word = t.u32(0, 0x00FFFFFF) | (t.u32(0, 255) << 24 if bad else 0xEA000000)
    if bad and (word >> 24) == 0xEA:
        word ^= 0x01000000
    c = _Calls(t)
    c.replace(0x8C064170, 'i-', 0, 2, put=((1, [word]),))
    return []
