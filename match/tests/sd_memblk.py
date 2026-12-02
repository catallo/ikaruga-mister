"""tests for match/src/sd_memblk.c (tools/difftest.py; match/GUIDE.md says how they are written).

The library's state (sd_state, at 8C12E430) and the memory block handles are built in the test's memory and the
program's global is pointed at the state. sdSysErrTrap (8C064510, Sega's error trap) is replaced by a recorder
(model.py's _Calls) that logs the routine and the error; everything else runs as the game's code in both runs.
Each routine's path is chosen by the call's number (_k): the state (missing, -1, set up), the handle (in use,
freed, junk, null, -1) and the handle's state (0, 1, 2: busy)."""
import struct

from model import _Calls

M = 0xFFFFFFFF
STATE = 0x8C12E430
SYS_ERR = 0x8C064510
MAGIC, FREED = 0x4B4C424D, 0x6B6C626D
COUNTS = {}

# sdMemBlkCreate reads sd_state->memblk (+0x4C) before its null check, so sd_state 0 makes the game's read of
# address 0x4C first (the boot ROM on the real board); the branch that sets 0xD000001 (8C05EE18-8C05EE1C) follows
# only that read. sdSysInit sets sd_state before any sound call, so the library never gets here with 0.
UNREACHED = {'sdMemBlkCreate': 'sd_state is set by sdSysInit before any sound call; the read of sd_state->memblk '
                               '(address 0x4C, the boot ROM on the board) comes before the check, so the branch only '
                               'follows that read'}


def _k(name, n=25):
    """the number of this call of the routine's test, modulo n"""
    c = COUNTS.get(name, 0)
    COUNTS[name] = c + 1
    return c % n


def _trap(t):
    """sdSysErrTrap replaced by a recorder: its error code noted. Its first argument (the routine that failed) is not
    noted: it is the routine itself, and ours is laid at another address than the game's (tools/difftest.py)"""
    c = _Calls(t)
    c.replace(SYS_ERR, '-i', 0, 1)
    return c


def _state(t, memblk=0, use=0, state=None):
    """the library's state: its memory block table at +0x4C and its count at +0x54; pointed at by sd_state"""
    st = t.buf(0x58) if state is None else state
    t.poke32(st + 0x4C, memblk)
    t.poke32(st + 0x54, use)
    t.poke32(STATE, st)
    return st


def _sd_state(t, k):
    """the library's state (set up, missing, -1) by the call's number"""
    which = (0, 0, 1, 0, 2)[k % 5]
    if which == 1:
        t.poke32(STATE, 0)
    elif which == 2:
        t.poke32(STATE, M)
    else:
        _state(t)


def _handle(t, which, stat=0):
    """a memory block handle: 0 in use, 1 freed, 2 junk, 3 null, 4 -1 (the magic word, then the state at +8)"""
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
        t.poke32(p, 0x12345678 if which == 2 else 0)
    t.poke32(p + 8, stat)
    return p


def _mode(k):
    """the call's (handle, state) choice: (in use, 0) most often, the rest spread over the others"""
    h = (0, 0, 1, 3, 0, 2, 4, 0, 0, 1, 0, 3, 0, 2, 0, 0, 1, 4, 0, 0, 2, 0, 3, 0, 1)[k]
    s = (0, 0, 0, 0, 2, 0, 0, 1, 0, 0, 2, 0, 0, 0, 1, 2, 0, 0, 0, 2, 0, 1, 0, 0, 0)[k]
    return h, s


# ---------------------------------------------------------------- the checks

def sdMemBlkCheck(t):
    t.ret = 'r0'
    _trap(t)
    k = _k('sdMemBlkCheck')
    _sd_state(t, k)
    h, _ = _mode(k)
    return [_handle(t, h)]


def sdMemBlkCreate(t):
    t.ret = 'r0'
    _trap(t)
    k = _k('sdMemBlkCreate')
    if k % 6 == 5:
        t.poke32(STATE, 0)
    else:
        free_at = (0, 63, 10, 40, -1, 5)[k % 6]
        table = []
        for i in range(64):
            if i == free_at:
                table.append(struct.pack('<I', FREED if k % 2 else 0) + bytes(0x3C))
            else:
                table.append(struct.pack('<I', MAGIC) + bytes(0x3C))
        base = t.bytes(b''.join(table))
        _state(t, base, (k * 7) % 64)
    hp = t.buf(4)
    return [hp]


def sdMemBlkGetStat(t):
    t.ret = 'r0'
    _trap(t)
    k = _k('sdMemBlkGetStat')
    _sd_state(t, k)
    h, _ = _mode(k)
    if k % 5 == 3:                      # a block in use, and no place for its state: the 0x7000203 error
        h = 0
        sp = 0
    else:
        sp = t.buf(4)
    p = _handle(t, h, stat=(0, 1, 2)[k % 3])
    return [p, sp]


def sdMemBlkSetStat(t):
    t.ret = 'r0'
    _trap(t)
    k = _k('sdMemBlkSetStat')
    _sd_state(t, k)
    h, _ = _mode(k)
    return [_handle(t, h), t.u32(0, M)]


def _set_all(t, name):
    _trap(t)
    k = _k(name)
    _sd_state(t, k)
    h, s = _mode(k)
    p = _handle(t, h, stat=s)
    return [p, t.u32(0, M), t.u32(0, M), t.u32(0, M), t.u32(0, M)]


def sdMemBlkSetRealUseAll(t):
    t.ret = 'r0'
    return _set_all(t, 'sdMemBlkSetRealUseAll')


def sdMemBlkSetUserSetAll(t):
    t.ret = 'r0'
    return _set_all(t, 'sdMemBlkSetUserSetAll')


def sdMemBlkSetPrm(t):
    t.ret = 'r0'
    return _set_all(t, 'sdMemBlkSetPrm')


def _set_one(t, name):
    _trap(t)
    k = _k(name)
    _sd_state(t, k)
    h, _ = _mode(k)
    return [_handle(t, h), t.u32(0, M), t.u32(0, M)]


def sdMemBlkSetRealUseCallback(t):
    t.ret = 'r0'
    return _set_one(t, 'sdMemBlkSetRealUseCallback')


def sdMemBlkSetUserSetCallback(t):
    t.ret = 'r0'
    return _set_one(t, 'sdMemBlkSetUserSetCallback')


def _set_two(t, name):
    _trap(t)
    k = _k(name)
    _sd_state(t, k)
    h, _ = _mode(k)
    return [_handle(t, h), t.u32(0, M)]


def sdMemBlkSetRealUsePtr(t):
    t.ret = 'r0'
    return _set_two(t, 'sdMemBlkSetRealUsePtr')


def sdMemBlkSetRealUseSz(t):
    t.ret = 'r0'
    return _set_two(t, 'sdMemBlkSetRealUseSz')


def sdMemBlkSetUserSetPtr(t):
    t.ret = 'r0'
    return _set_two(t, 'sdMemBlkSetUserSetPtr')


def sdMemBlkSetUserSetSz(t):
    t.ret = 'r0'
    return _set_two(t, 'sdMemBlkSetUserSetSz')
