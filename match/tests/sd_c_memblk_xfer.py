"""tests for match/src/sd_c_memblk_xfer.c (tools/difftest.py; match/GUIDE.md says how they are written).

The library's state (sd_state, 8C12E430) is built in the test's memory with the fields by offset, and the handles as in
sd_memblk.py. The game's routines that touch the G2 DMA channel, the timer, the sound driver or the CPU transfer are
recorders (model.py's _Calls) that log their arguments and return what the test chooses; sdSysServer's recorder also
clears the state's current-transfer field, so the waits in the library end. The game's own routines that only read
and write the library's state run deep in both runs (the handle checks, the queue, the destroy, the G2 interrupt
value). The DMA log's index can be negative (the game wraps it): its record is then written before the log's table,
so the log has a prefix buffer."""
import struct

from common import ARENA
from model import _Calls

M = 0xFFFFFFFF
STATE = 0x8C12E430
SYS_ERR = 0x8C064510
MAGIC, FREED = 0x4B4C424D, 0x6B6C626D
COUNTS = {}

# the game's routines that are recorders here: their signatures (match/GUIDE.md)
SIGS = {
    'FUN_8c02ad48': 'piiiiiipp>i',      # the DMA channel set up: 9 arguments, two of them on the stack
    'FUN_8c02af68': 'pi>i',
    'FUN_8c02aad4': 'pi>i',
    'FUN_8c02aa84': 'p-',       # its second argument is a stack address: not noted
    'FUN_8c02a9f8': 'p',
    'sdMemBlkCpuTransfer': 'pi>i',
    'syTmrGetCount': '>i',
}
ADDR = {'FUN_8c02ad48': 0x8C02AD48, 'FUN_8c02af68': 0x8C02AF68, 'FUN_8c02aad4': 0x8C02AAD4,
        'FUN_8c02aa84': 0x8C02AA84, 'FUN_8c02a9f8': 0x8C02A9F8, 'sdMemBlkCpuTransfer': 0x8C05ED50,
        'syTmrGetCount': 0x8C02A5A6, 'sdSysServer': 0x8C0647AC}

# the instructions no run here reaches, with the reason (match/GUIDE.md)
UNREACHED = {}

# the handle's fields and the state's (offsets)
F = dict(magic=0x00, stat=0x08, real_ptr=0x1C, real_sz=0x20, real_cb=0x24, real_cb_arg=0x28, time=0x2C)
S = dict(memblk=0x4C, memblk_num=0x50, use=0x54, log=0x58, log_num=0x5C, transfers=0x60, ends=0x64, dma_ch=0x68,
         cur=0x6C, soft=0x70, mode=0x74, queue=0x78, queue_num=0x7C, push=0x80, pop=0x84, count=0x88,
         keep30=0x30, keep438=0x438, keep464=0x464)
COUNT_GLOBAL = 0x8C12E440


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


def _state(t, running=True, **fields):
    """the library's state: junk, the fields by name (S) set, sd_state pointed at it (0 when not running)"""
    if not running:
        t.poke32(STATE, 0)
        return 0
    st = t.buf(0xD00)
    for name, v in fields.items():
        t.poke32(st + S[name], v & M)
    t.poke32(STATE, st)
    return st


def _handle(t, which, **fields):
    """a memory block handle: 0 in use, 1 freed, 2 junk, 3 null, 4 -1; then the fields by name (F) set"""
    if which == 3:
        return 0
    if which == 4:
        return M
    p = t.buf(0x40)
    t.poke32(p, MAGIC if which == 0 else FREED if which == 1 else 0x12345678)
    for name, v in fields.items():
        t.poke32(p + F[name], v & M)
    return p


def _recorder(t, name, ret=0, tag=0, put=()):
    """the game's routine ADDR[name] replaced by a recorder with SIGS[name]"""
    _Calls(t).replace(ADDR[name], SIGS[name], ret, tag, put=put)


def _assemble(t, code):
    """model.py's assembly of a recorder (sd2_sys.py's): the code words, ('lit', reg, value) a literal loaded into reg"""
    if len(code) % 2:
        code.append(0x0009)
    lits, out = [], []
    for i, c in enumerate(code):
        if isinstance(c, tuple):
            at = len(code) * 2 + 4 * len(lits)
            lits.append(c[2])
            c = 0xD000 | c[1] << 8 | (at - ((2 * i + 4) & ~3)) // 4
        out.append(c)
    return t.bytes(struct.pack('<%dH' % len(out), *out) + struct.pack('<%dI' % len(lits), *lits))


def _sdsys_server(t, st):
    """sdSysServer replaced by a recorder that clears the state's current-transfer field (+0x6C), so a wait ends"""
    rec = _assemble(t, [('lit', 1, st + S['cur']), 0xE000, 0x2102, 0x000B, 0x0009])   # mov #0,r0; mov.l r0,@r1; rts
    addr = ADDR['sdSysServer']
    jump = struct.pack('<3H', 0xD001, 0x402B, 0x0009) + (b'\x09\x00' if addr % 4 == 0 else b'')
    for i, x in enumerate(jump + struct.pack('<I', rec)):
        t.poke8(addr + i, x)


def _zeros_queue(t, n, entries=()):
    """a queue table of n entries of 8 bytes: zeros, or the handles given (blk, arg) in order"""
    body = bytearray(8 * n)
    for i, (blk, arg) in enumerate(entries):
        struct.pack_into('<II', body, 8 * i, blk & M, arg & M)
    return t.bytes(bytes(body))


# ---------------------------------------------------------------- the routines

def sd_memblk_dma_fail(t):
    t.ret = None
    k = _k('sd_memblk_dma_fail')
    t.poke32(COUNT_GLOBAL, k * 3)
    return []


def sdMemBlkDestroyAll(t):
    t.ret = 'r0'
    _trap(t)
    k = _k('sdMemBlkDestroyAll')
    entries = []
    for i in range(64):
        magic = (MAGIC, MAGIC, FREED, 0x12345678, MAGIC)[(i + k) % 5]
        entries.append(struct.pack('<I', magic) + bytes(t.rng.randrange(256) for _ in range(0x3C)))
    tbl = t.bytes(b''.join(entries))
    keep = [tbl + 0x40 * (k % 64), tbl + 0x40 * ((k * 7 + 3) % 64), 0, M, tbl + 0x40 * ((k * 3) % 64)]
    if k % 6 == 5:
        _state(t, running=False)
        return []
    _state(t, memblk=tbl, use=64, queue=t.buf(0x200), keep30=keep[k % 5], keep438=keep[(k + 1) % 5],
           keep464=keep[(k + 3) % 5])
    return []


def sdMemBlkInit(t):
    t.ret = 'r0'
    _trap(t)
    k = _k('sdMemBlkInit')
    chan = t.buf(0x40)
    _recorder(t, 'FUN_8c02aad4', 0, 1, put=[(0, [chan])])
    running = k % 7 != 6
    _state(t, running=running)
    n = (0, 1, 2, 3, 1, 0, 2, 4, 0)[k % 9]
    nlog = (1, 2, 0, 4, 1, 2, 3, 1, 0)[k % 9]
    tbl = 0 if k % 11 == 10 else t.buf(64 * max(n, 1))
    log = 0 if k % 13 == 12 else t.buf(64 * max(nlog, 1))
    return [tbl, n, log, nlog]


def sdMemBlkSetTransferMode(t):
    t.ret = 'r0'
    _trap(t)
    k = _k('sdMemBlkSetTransferMode')
    running = k % 8 != 7
    st = _state(t, running=running, cur=(0x44, 0, 0x44, 0)[k % 4] if running else 0, mode=0)
    if running:
        _sdsys_server(t, st)
    mode = (0, 1, 2, 1, 0)[k % 5]
    return [mode]


def sdMemBlkServer(t):
    t.ret = 'r0'
    k = _k('sdMemBlkServer')
    chan = t.buf(0x40)
    st = _state(t, dma_ch=chan, soft=(1, 1, 1, 1, 2)[k % 5], cur=(0, 0x55, 1, 0, 0x55)[k % 5])
    busy = (0, 1, 0, 0, 0)[k % 5]
    _recorder(t, 'FUN_8c02aa84', 0, 1, put=[(1, [busy])])
    _recorder(t, 'FUN_8c02a9f8', 0, 2)
    return []


def sdMemBlkDmaTransfer(t):
    t.ret = 'r0'
    _trap(t)
    k = _k('sdMemBlkDmaTransfer')
    chan = t.buf(0x40)
    _recorder(t, 'FUN_8c02ad48', (0, 0x90180, 0)[k % 3], 1)
    _recorder(t, 'FUN_8c02af68', (0, 0, 0x90180, 0)[k % 4], 2)
    _recorder(t, 'syTmrGetCount', 7, 3)
    pre = t.buf(0x100)
    log = t.buf(0x2000)
    if k % 9 == 8:
        _state(t, running=False)
    else:
        idx = (0, 5, 255, -1, -2, 7, 254)[k % 7]
        _state(t, dma_ch=chan, log=log, log_num=256, transfers=(k * 5) % 9)
        t.poke32(0x8C12E444, idx & M)
    sz = 0x40 if k % 5 != 4 else 0x30
    p = _handle(t, (0, 0, 0, 1, 0, 2, 0, 3, 0, 4)[k % 10], real_sz=sz, real_ptr=t.u32(0, M),
                real_cb=t.u32(0, M))
    off = (0x1000, 0x40, 0x7FFF00, 0x0)[k % 4] + (k * 0x20)
    return [p, off]


def sdMemBlkEndTransferHandller(t):
    t.ret = None
    _trap(t)
    k = _k('sdMemBlkEndTransferHandller')
    _recorder(t, 'syTmrGetCount', 5 + k % 7, 1)
    _recorder(t, 'sdMemBlkCpuTransfer', 0, 2)
    _recorder(t, 'FUN_8c02ad48', 0, 3)
    _recorder(t, 'FUN_8c02af68', (0, 0x90180)[k % 2], 4)
    good = _handle(t, 0, real_sz=0x40, real_ptr=t.u32(0, M), real_cb=0)
    entries = [(good, t.u32(0, M)), (_handle(t, 0, real_sz=0x40, real_cb=0), t.u32(0, M))]
    qn = 2
    cnt = (2, 1, 0, 2)[k % 4]
    _state(t, queue=_zeros_queue(t, qn, entries), queue_num=qn, count=cnt, push=0, pop=0, mode=(0, 1, 2)[k % 3],
           dma_ch=t.buf(0x40), log=t.buf(0x2000), log_num=256, transfers=3, ends=1)
    t.poke32(0x8C12E444, 2)
    p = _handle(t, (0, 0, 1, 0, 2)[k % 5], real_cb=(0, M, 0)[k % 3] if False else 0)
    p = t.buf(0x40)
    t.poke32(p, MAGIC)
    t.poke32(p + F['stat'], 1 if k % 7 == 6 else (0 if k % 2 else 2))
    t.poke32(p + F['real_sz'], 0x40)
    t.poke32(p + F['real_cb'], (0, M, 0)[k % 3])
    t.poke32(p + F['real_cb_arg'], t.u32(0, M))
    return [p]


def sdMemBlkTransfer(t):
    t.ret = 'r0'
    _trap(t)
    k = _k('sdMemBlkTransfer')
    _recorder(t, 'sdMemBlkCpuTransfer', 0x3000002 if k % 2 else 0, 1)
    _recorder(t, 'FUN_8c02ad48', (0, 0x90180, 0, 0)[k % 4], 2)
    _recorder(t, 'FUN_8c02af68', 0, 3)
    _recorder(t, 'FUN_8c02aa84', 0, 4, put=[(1, [0])])
    _recorder(t, 'FUN_8c02a9f8', 0, 5)
    _recorder(t, 'syTmrGetCount', 9, 6)
    running = k % 11 != 10
    mode = (0, 1, 1, 0, 1, 2, 1)[k % 7]
    qn = 2
    cnt = (0, 0, 2, 1, 0)[k % 5]
    chan = t.buf(0x40)
    st = _state(t, running=running, soft=(1, 0, 5)[k % 3], mode=mode, dma_ch=chan,
                cur=(0, 0x33, 0, 0)[k % 4], queue=_zeros_queue(t, qn), queue_num=qn, count=cnt, push=0, pop=0,
                log=t.buf(0x2000), log_num=256, transfers=1)
    if running:
        _sdsys_server(t, st)
    p = _handle(t, (0, 0, 0, 1, 0, 2, 4, 0, 3, 0)[k % 10], stat=(0, 0, 2, 0)[k % 4],
                real_sz=0x40, real_cb=(M, 0, M, M)[k % 4], real_ptr=t.u32(0, M))
    return [p, t.u32(0, M)]
