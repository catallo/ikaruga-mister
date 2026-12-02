"""tests for match/src/sd_c_memblk_cb.c (tools/difftest.py; match/GUIDE.md says how they are written).

The library's state (sd_state, 8C12E430) is a block of junk in the test's memory, and the memory block handles are
built with their fields set by offset (sd_memblk.py's way). sdMemBlkCheck is the game's (run deep); sdSysErrTrap is a
recorder (model.py's _Calls). A handle's callback is 0, -1, or a recorder that logs its argument (the callbacks run
through the game's code in both runs)."""
from model import _Calls

M = 0xFFFFFFFF
STATE = 0x8C12E430
SYS_ERR = 0x8C064510
MAGIC, FREED = 0x4B4C424D, 0x6B6C626D
COUNTS = {}

# the instructions no run here reaches, with the reason (match/GUIDE.md)
UNREACHED = {}


def _k(name, n=25):
    """the number of this call of the routine's test, modulo n"""
    c = COUNTS.get(name, 0)
    COUNTS[name] = c + 1
    return c % n


def _trap(t):
    """sdSysErrTrap replaced by a recorder: its error noted; the routine's own address (its first argument) is not"""
    c = _Calls(t)
    c.replace(SYS_ERR, '-i', 0, 1)
    return c


def _state(t, running=True):
    """the library's state: junk, sd_state set (or 0 when not running)"""
    if not running:
        t.poke32(STATE, 0)
        return
    t.poke32(STATE, t.buf(0xD00))


def _handle(t, which, fields):
    """a memory block handle: 0 in use, 1 freed, 2 junk, 3 null, 4 -1; then the fields given by offset"""
    if which == 3:
        return 0
    if which == 4:
        return M
    p = t.buf(0x40)
    if which == 0:
        t.poke32(p, MAGIC)
    elif which == 1:
        t.poke32(p, FREED)
    else:
        t.poke32(p, 0x12345678)
    for off, v in fields.items():
        t.poke32(p + off, v & M)
    return p


def _recorder_cb(t, tag):
    """a callback that logs its argument (the recorder is the callback's address)"""
    return _Calls(t).recorder('i', 0, tag)


def _sel(k):
    """the handle's kind for the call k: mostly in use, the others spread over the checks' errors"""
    return (0, 0, 1, 3, 0, 2, 4, 0, 0, 1, 0, 3, 0, 0, 2, 0, 1, 4, 0, 0, 0, 2, 0, 3, 0)[k]


# ---------------------------------------------------------------- the getters

def _getter(t, name, field_offs, sel_hint):
    _trap(t)
    k = _k(name)
    _state(t, running=k % 9 != 8)
    fields = {off: t.u32(0, M) for off in field_offs}
    p = _handle(t, _sel(k), fields)
    return p


def sdMemBlkGetRealUseSz(t):
    t.ret = 'r0'
    _trap(t)
    k = _k('sdMemBlkGetRealUseSz')
    _state(t, running=k % 9 != 8)
    p = _handle(t, _sel(k), {0x20: t.u32(0, M)})
    sz = 0 if k % 5 == 4 else t.buf(4)
    return [p, sz]


def sdMemBlkGetUserSetCallback(t):
    t.ret = 'r0'
    _trap(t)
    k = _k('sdMemBlkGetUserSetCallback')
    _state(t, running=k % 9 != 8)
    p = _handle(t, _sel(k), {0x14: t.u32(0, M), 0x18: t.u32(0, M)})
    cb = 0 if k % 5 == 3 else t.buf(4)
    arg = t.buf(4)
    return [p, cb, arg]


def sdMemBlkGetUserSetPtr(t):
    t.ret = 'r0'
    _trap(t)
    k = _k('sdMemBlkGetUserSetPtr')
    _state(t, running=k % 9 != 8)
    p = _handle(t, _sel(k), {0xC: t.u32(0, M)})
    return [p, 0 if k % 5 == 4 else t.buf(4)]


def sdMemBlkGetUserSetSz(t):
    t.ret = 'r0'
    _trap(t)
    k = _k('sdMemBlkGetUserSetSz')
    _state(t, running=k % 9 != 8)
    p = _handle(t, _sel(k), {0x10: t.u32(0, M)})
    return [p, 0 if k % 5 == 4 else t.buf(4)]


# ---------------------------------------------------------------- the callbacks

def _callbacks(t, name, cb_off, arg_off):
    _trap(t)
    k = _k(name)
    _state(t, running=k % 9 != 8)
    kind = (0, 1, 2, 0, 2, 1, 0, 2, 0, 1, 2, 0, 0)[k % 13]   # 0: a recorder, 1: null, 2: -1
    cb = (_recorder_cb(t, 1), 0, M)[kind]
    p = _handle(t, _sel(k), {cb_off: cb, arg_off: t.u32(0, M)})
    return [p]


def sdMemBlkExecuteRealUseCallback(t):
    t.ret = 'r0'
    return _callbacks(t, 'sdMemBlkExecuteRealUseCallback', 0x24, 0x28)


def sdMemBlkExecuteUserSetCallback(t):
    t.ret = 'r0'
    return _callbacks(t, 'sdMemBlkExecuteUserSetCallback', 0x14, 0x18)


def sd_memblk_exec_real_trap(t):
    t.ret = 'r0'
    return _callbacks(t, 'sd_memblk_exec_real_trap', 0x24, 0x28)
