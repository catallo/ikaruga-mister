"""tests for match/src/sd_c_memblk_queue.c (tools/difftest.py; match/GUIDE.md says how they are written).

The library's state (sd_state, 8C12E430) is built in the test's memory with the queue's fields set by offset; the
memory block handles that Push checks (sdMemBlkCheck, the game's, run deep) are built as in sd_memblk.py. sdSysErrTrap
(8C064510) is a recorder (model.py's _Calls) that logs the error. Each routine's path is chosen by the call's number:
no state, the queue full or not, the push and pop indices (the wrap), the handle's kind."""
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


def _state(t, num=0, table=0, push=0, pop=0, count=0):
    """the library's state with the queue's fields (+0x78 table, +0x7C size, +0x80 push, +0x84 pop, +0x88 count)"""
    st = t.buf(0xD00)
    for off, v in ((0x78, table), (0x7C, num), (0x80, push), (0x84, pop), (0x88, count)):
        t.poke32(st + off, v & M)
    t.poke32(STATE, st)
    return st


def _no_state(t):
    t.poke32(STATE, 0)


def _handle(t, which):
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
        t.poke32(p, 0x12345678)
    return p


# ---------------------------------------------------------------- the queue

def sdMemBlkQueueInit(t):
    t.ret = 'r0'
    _trap(t)
    k = _k('sdMemBlkQueueInit')
    if k % 7 == 6:
        _no_state(t)
        n = 3
    else:
        _state(t)
        n = (0, 1, 2, 5, 3, 0, 4)[k % 7]
    buf = t.buf(8 * 6)
    return [buf, n]


def sdMemBlkQueueGetPushNum(t):
    t.ret = 'r0'
    _trap(t)
    k = _k('sdMemBlkQueueGetPushNum')
    if k % 4 == 3:
        _no_state(t)
    else:
        _state(t, count=(k * 3) % 7)
    return [t.buf(4)]


def sdMemBlkQueuePop(t):
    t.ret = 'r0'
    _trap(t)
    k = _k('sdMemBlkQueuePop')
    if k % 6 == 5:
        _no_state(t)
    else:
        num = 1 + k % 4
        pop = num - 1 if k % 3 == 0 else k % num       # the last entry (the index wraps) or another
        _state(t, num=num, table=t.buf(8 * num), pop=pop, count=1 + k % 5)
    return [t.buf(4), t.buf(4)]


def sdMemBlkQueuePush(t):
    t.ret = 'r0'
    _trap(t)
    k = _k('sdMemBlkQueuePush')
    if k % 8 == 7:
        _no_state(t)
        h = _handle(t, 0)
    else:
        num = 1 + k % 3
        full = k % 5 == 4
        count = num if full else k % num
        push = num - 1 if k % 2 else 0
        _state(t, num=num, table=t.buf(8 * num), push=push, count=count)
        which = 0 if full else (0, 0, 1, 3, 0, 2, 4, 0, 1, 0)[k % 10]
        h = _handle(t, which)
    return [h, t.u32(0, M)]
