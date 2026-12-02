"""tests for match/src/sd_b_host.c (tools/difftest.py; match/GUIDE.md says how they are written).

The library's state (sd_state, 8C12E430) is built in the test's memory with the fields the routines read, by offset:
the ring (+0x10 entries, +0x14 count, +0x18 queued, +0x1C write index, +0x20 read index, +0x24 busy), the primary buffer
(+8 its memory, +0xC its count, +0x30 its memory block, +0xA0 the driver's address, +0x98 the G2 object).
The callees that touch the hardware or the other routines are recorders (model.py's _Calls): the timer, the G2 side
(FUN_8c0641c0, FUN_8c0642ac), the memory block's set-up, transfer and send, the error trap. Each call's path comes from
its number (_k): the state (missing, set up), the ring's counts and wraps, the entries (valid or not), the callee results."""
import struct

from common import ARENA
from model import _Calls

M = 0xFFFFFFFF
STATE = 0x8C12E430
RUNNING = 0x8C12E42C
SYS_ERR = 0x8C064510
TMR = 0x8C02A5A6
QUEUE = 0x8C05EB6C
SEND = 0x8C05E7C8
FLUSH_CB = 0x8C05E94C
G2_FLAG = 0x8C0641C0
G2_SET = 0x8C0642AC
MB_CREATE = 0x8C05EDE8
MB_SET_PRM = 0x8C05FAE8
MB_TRANSFER = 0x8C05FE60
ENTRY_CB = 0x8C05F234
COUNTS = {}

UNREACHED = {}

SIGS = {'syTmrGetCount': '>i', 'FUN_8c0641c0': 'pi', 'FUN_8c0642ac': 'pi', 'sdMemBlkCreate': 'p>i',
        'sdMemBlkSetPrm': 'ppipp>i', 'sdMemBlkTransfer': 'pi>i', 'sdHostCmd2ndBufSend': '>i'}


def _k(name, n=25):
    """the number of this call of the routine's test, modulo n"""
    c = COUNTS.get(name, 0)
    COUNTS[name] = c + 1
    return c % n


def _trap(t):
    c = _Calls(t)
    c.replace(SYS_ERR, '-i', 0, 1)
    return c


def _state(t, fields=None, missing=False):
    """the library's state at 0xD00 bytes of junk, the fields given by offset set; sd_state is 0 when missing"""
    if missing:
        t.poke32(STATE, 0)
        return None
    st = t.buf(0xD00)
    for off, v in (fields or {}).items():
        struct.pack_into('<I', t.mem, st - ARENA + off, v & M)
    t.poke32(STATE, st)
    return st


def _entries(t, n, valid):
    """n ring entries of 0x20 bytes: valid (1 or 0) and a timer, then the command's bytes; valid is a pattern of 1s
    where valid(i) is true"""
    out = b''
    for i in range(n):
        out += struct.pack('<II', 1 if valid(i) else 0, t.rng.randrange(M)) + bytes(t.rng.randrange(256) for _ in range(24))
    return t.bytes(out) if n else t.buf(0x20)


# ---------------------------------------------------------------- the host command queue

def FUN_8c05eb6c(t):
    t.ret = 'r0'
    _trap(t)
    c = _Calls(t)
    c.replace(TMR, '', ret=0x5A5A, tag=2)
    k = _k('FUN_8c05eb6c')
    cmd = t.bytes(bytes(t.rng.randrange(256) for _ in range(20)))
    if k % 6 == 5:
        _state(t, missing=True)
    else:
        cap = 4
        ring = _entries(t, cap, lambda i: False)
        widx = cap - 1 if k % 3 == 0 else t.rng.randrange(cap)
        pending = 0x200 if k % 5 == 4 else t.rng.randrange(0x100)
        _state(t, {0x10: ring, 0x14: cap, 0x18: pending, 0x1C: widx, 0x20: 0, 0x24: 0})
    return [cmd]


def sdHostCmd2ndBufInit(t):
    t.ret = 'r0'
    _trap(t)
    k = _k('sdHostCmd2ndBufInit')
    if k % 6 == 5:
        _state(t, missing=True)
    else:
        _state(t, {0x10: 0, 0x14: 0, 0x18: 7, 0x1C: 3, 0x20: 2, 0x24: 1})
    count = (0, 1, 2, 3)[k % 4]
    buf = t.buf(0x80)
    return [buf, count]


def _flush_recorders(t, c, k):
    """the memory block's set-up and transfer (the flush's), with the results the call's number picks"""
    setp = (0, 0, 0x7000101, 0)[k % 4]
    xfer = (0, 0x6000001, 0, 0x6000001)[k % 3]
    c.replace(MB_SET_PRM, 'ppi-p', setp, 3)
    c.replace(MB_TRANSFER, 'pi', xfer, 4)


def sdHostCmd2ndBufSend(t):
    t.ret = 'r0'
    _trap(t)
    c = _Calls(t)
    k = _k('sdHostCmd2ndBufSend')
    g2busy = 1 if k % 7 == 3 else 0
    c.replace(G2_FLAG, 'p-', 0, 5, put=((1, [g2busy]),))
    _flush_recorders(t, c, k)
    if k % 6 == 5:
        _state(t, missing=True)
        return []
    cap = (3, 0, 40, 5, 3, 40)[k % 6]
    pending = cap if k % 2 else 2
    ring = _entries(t, cap, lambda i: i % 4 != 3 and not (k % 9 == 8 and i == 0))
    ridx = cap - 1 if k % 3 == 0 and cap else 0
    fields = {0x10: ring, 0x14: cap, 0x18: pending, 0x1C: 0, 0x20: ridx, 0x24: 1 if k % 6 == 4 else 0,
              0x0C: 0x20 if k % 9 == 8 else 0, 0x98: t.buf(16), 0x08: t.buf(0x200), 0x30: t.buf(0x40), 0xA0: 0x6000}
    _state(t, fields)
    return []


def _prim_fields(t, n, k):
    return {0x08: t.buf(0x200), 0x0C: n, 0x30: t.buf(0x40), 0xA0: t.u32(0, M), 0x98: t.buf(16), 0x28: 0,
            0x2C: 0, 0x24: k % 2}


def sdHostCmdPrimBufFlush(t):
    t.ret = 'r0'
    _trap(t)
    c = _Calls(t)
    k = _k('sdHostCmdPrimBufFlush')
    _flush_recorders(t, c, k)
    n = (0, 3, 0x20, 4, 2)[k % 5]
    _state(t, _prim_fields(t, n, k))
    return []


def sdHostCmdPrimBufFlushCallback(t):
    c = _Calls(t)
    k = _k('sdHostCmdPrimBufFlushCallback')
    c.replace(G2_SET, 'pi', 0, 6)
    n = (0, 1, 0x20, 5)[k % 4]
    _state(t, _prim_fields(t, n, k))
    return [t.rng.randrange(M)]


def sdHostCmdPrimBufInit(t):
    t.ret = 'r0'
    _trap(t)
    c = _Calls(t)
    k = _k('sdHostCmdPrimBufInit')
    setc = 0x7000101 if k % 3 == 2 else 0
    c.replace(MB_CREATE, 'p', setc, 7, put=((0, [0x6E6E6E6E]),))
    buf = t.buf(0x200)
    if k % 6 == 5:
        _state(t, missing=True)
    else:
        _state(t, {0x0C: 9, 0x08: 0, 0x30: 0})
    return [buf]


def sdHostCmdPrimBufSet(t):
    t.ret = 'r0'
    _trap(t)
    k = _k('sdHostCmdPrimBufSet')
    n = 0x20 if k % 5 == 4 else t.rng.randrange(0x20)
    e = _entries(t, 1, lambda i: True)
    _state(t, {0x0C: n, 0x08: t.buf(0x200), 0x18: 5})
    return [e]


def sdHostCmdServer(t):
    t.ret = 'r0'
    c = _Calls(t)
    k = _k('sdHostCmdServer')
    c.replace(SEND, '', 0, 8)
    running = 0 if k % 4 == 3 else 1
    t.poke32(RUNNING, running)
    queued = (0xFFFFFFFF, 0, 1, 2, 5)[k % 5]
    if k % 6 == 5:
        _state(t, missing=True)
    else:
        _state(t, {0x18: queued})
    return []
