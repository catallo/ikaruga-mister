"""tests for match/src/sd_a_finish.c (tools/difftest.py; match/GUIDE.md says how they are written).

sdDrvFinish waits on the driver through callees that are all recorders (_Calls) here. The queue's count is 0 or less;
the check (sdDrvCheckExecute) and the queueing (FUN_8c05eb6c) return what the case says; the driver's byte is 0 and
its word -1, so those waits end. The host command's wait and the state's pending count (+0x6C) need each other:
sdSysHostCmdOnce sets the count to 3, and sdSysServer takes one off while it is not 0, so the waits that test the
count run their bodies. The library state is missing on the first call (0xD000001), the check fails on the second,
the queueing on the third; the rest finish the driver. The recorders with code of their own (sdSysServer,
sdSysHostCmdOnce) are assembled here, in the test's memory, and put in place of the callee as _Calls.replace does."""
import struct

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


def _asm(t, code):
    """SH-4 words in the test's memory: ints, and ('lit', reg, value) for mov.l of a value into reg (a literal
    after the code; the code is kept an even number of words)"""
    if len(code) % 2:
        code = code + [0x0009]
    lits, out = [], []
    for i, c in enumerate(code):
        if isinstance(c, tuple):
            at = len(code) * 2 + 4 * len(lits)
            lits.append(c[2])
            c = 0xD000 | c[1] << 8 | (at - ((2 * i + 4) & ~3)) // 4
        out.append(c)
    return t.bytes(struct.pack('<%dH' % len(out), *out) + struct.pack('<%dI' % len(lits), *lits))


def _own(c, code, addr, sig=''):
    """the routine at addr becomes a jump to the test's own code (code: _asm's address), as _Calls.replace does"""
    c.recorder = lambda *a, **kw: code
    c.replace(addr, sig)
    del c.recorder


def sdDrvFinish(t):
    t.ret = 'r0'
    k = _k('sdDrvFinish')
    c = _Calls(t)
    c.replace(SYS_ERR, '-i', 0, 1)
    st = t.buf(0x100)
    if k == 0:
        t.poke32(STATE, 0)
    else:
        t.poke32(STATE, st)
        t.poke32(st + 0x98, t.buf(0x40))
        t.poke32(st + 0x8C, t.buf(0x40))
        t.poke32(st + 0x6C, 0)
    t.poke32(FLAG, 1)
    check = 0xB000001 if k == 1 else 0
    queued = 0x9000001 if k == 2 else 0
    # sdMemBlkQueueGetPushNum: the queue's count, from a cell that goes down by one each call (0 to 3 at first), so
    # the loop runs that many times more
    cell = t.buf(4)
    t.poke32(cell, t.u32(0, 3))
    queue = _asm(t, [('lit', 1, cell), 0x6212, 0x2422, 0x72FF, 0x2122, 0x000B, 0xE000])
    _own(c, queue, 0x8C05F778, 'p')                         # reads its pointer (r4): noted for the signature
    # sdSysServer: the pending count (+0x6C) down by one while it is not 0
    srv = _asm(t, [('lit', 1, st + 0x6C), 0x6012, 0x2008, 0x8901, 0x70FF, 0x2102, 0x000B, 0xE000])
    _own(c, srv, 0x8C0647AC)
    c.replace(0x8C05DBFC, '', check, 4)                     # sdDrvCheckExecute
    c.replace(0x8C064460, '', 0, 5)                         # sdSndStopAll
    c.replace(0x8C063CF4, '', 0, 6)                         # sdSndClearFxPrg
    # sdSysHostCmdOnce: the pending count set to 3, returns 0
    host = _asm(t, [('lit', 1, st + 0x6C), 0xE203, 0x2122, 0x000B, 0xE000])
    _own(c, host, 0x8C06461C)
    c.replace(0x8C0641C0, 'i-', 0, 8, put=((1, [0]),))      # the driver's byte: 0
    c.replace(0x8C064170, 'i-', 0, 9, put=((1, [M]),))      # the driver's word: -1 (the wait ends)
    c.replace(0x8C05EB6C, 'p', queued, 10)                  # FUN_8c05eb6c: queues the command
    return []
