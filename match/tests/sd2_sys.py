"""tests for match/src/sd2_sys.c (tools/difftest.py; match/GUIDE.md says how they are written).

The library's state (sd_state, 8C12E430) is a block of junk in the test's memory, with the fields the routine reads
set by offset. The routines' callees that touch the sound driver (the host command queue, the ports' servers, the
sound memory, the ARM7) are recorders (model.py's _Calls) that log their arguments and return what the test chooses;
the host command queue's own counter (sd_state +0x18) is decremented by a recorder written here, so the busy loops
of sdSysHostCmdBufFlush end as the driver's do. The other routines of the library run as the game's code."""
import struct

from common import ARENA
from model import _Calls

M = 0xFFFFFFFF
STATE, RUNNING = 0x8C12E430, 0x8C12E42C
CMD_SLOTS = 0x8C12E9EC
ERR_TRAP_ROUTINE, ERR_TRAP_CODE = 0x8C0DA830, 0x8C0DA834
HOST_CMD_SERVER, MEMBLK_SERVER, MIDI_SERVER, SHOT_SERVER, PSTM_SERVER = 0x8C05EB10, 0x8C05FA68, 0x8C060D04, 0x8C063838, 0x8C062398
CMD_QUEUE, DRV_FINISH, ARM7_RESET, SND_MEM_CLEAR = 0x8C05EB6C, 0x8C05DC84, 0x8C05D390, 0x8C06405C
FUN_C504, FUN_A9B4 = 0x8C02C504, 0x8C02A9B4
MEMBLK_INIT, MEMBLK_QUEUE_INIT, PRIM_BUF_INIT, BUF2_INIT, MODULE_REF_INIT = 0x8C05F620, 0x8C05F7B8, 0x8C05E9E0, 0x8C05E71C, 0x8C0616F0
MEMBLK_TRANSFER, MEMBLK_CREATE = 0x8C05FCC0, 0x8C05EDE8
BUSY, NO_ENOUGH, NO_INIT, RANGE = 0x0B000003, 0x0A000001, 0x0D000001, 0x03000001

COUNTS = {}

# the instructions no run here reaches, with the reason (match/GUIDE.md)
UNREACHED = {}


def _k(name, n=25):
    """the number of this call of the routine's test, modulo n: the 25 calls take the cases in turn"""
    c = COUNTS.get(name, 0)
    COUNTS[name] = c + 1
    return c % n


def _state(t, fields=None, running=None):
    """the library's state: 0xD00 bytes of junk with the fields given by offset (the callback zero unless given);
    sd_state and the running flag are poked. Returns the state's address."""
    st = t.buf(0xD00)
    base = {0xC88: 0, 0xC84: 0x5A5A0001, 0x68: 0x5A5A0002, 0x70: 0x5A5A0003}
    base.update(fields or {})
    for off, v in base.items():
        struct.pack_into('<I', t.mem, st - ARENA + off, v & M)
    t.poke32(STATE, st)
    t.poke32(RUNNING, 1 if running is None else running)
    return st


def _no_state(t):
    t.poke32(STATE, 0)
    t.poke32(RUNNING, 0)


def _assemble(t, code):
    """model.py's assembly of a recorder: the code words, ('lit', reg, value) being a literal loaded into reg;
    returns the code's address in the test's memory"""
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


def _host_recorder(t, drv, busy):
    """sdHostCmdServer: the queue's count (drv +0x18) goes down by one; while it is then above 0, returns busy
    (0xB000003, the driver busy), else returns what r0 holds (the count: 0 when it is done)"""
    code = [('lit', 1, drv),        # mov.l drv,r1
            0x5016,                 # mov.l @(0x18,r1),r0
            0x70FF,                 # add #-1,r0
            0x1106,                 # mov.l r0,@(0x18,r1)
            0x4015,                 # cmp/pl r0
            0x8B00,                 # bf +0: not above 0, skip the busy result (the next instruction)
            ('lit', 0, busy),       # mov.l busy,r0
            0x000B, 0x0009]         # rts; nop
    return _assemble(t, code)


def _host_cmd_server(t, drv, busy):
    """replaces sdHostCmdServer with _host_recorder"""
    rec = _host_recorder(t, drv, busy)
    jump = struct.pack('<3H', 0xD001, 0x402B, 0x0009) + (b'\x09\x00' if HOST_CMD_SERVER % 4 == 0 else b'')
    for i, x in enumerate(jump + struct.pack('<I', rec)):
        t.poke8(HOST_CMD_SERVER + i, x)


def _recorder(t, addr, sig='', ret=0, tag=0):
    c = _Calls(t)
    c.replace(addr, sig, ret, tag)
    return c


# ---------------------------------------------------------------- the error trap and its callback

def sdSysErrTrap(t):
    k = _k('sdSysErrTrap')
    t.ret = None
    routine, err = t.u32(0, M), t.u32(0, M)
    if k % 3 == 0:
        _no_state(t)
    elif k % 3 == 1:
        _state(t, {0xC88: 0})
    else:
        c = _Calls(t)
        rec = c.recorder('iii', 0, 2)
        _state(t, {0xC88: rec})
    return [routine, err]


# ---------------------------------------------------------------- the G2 DMA's soft interrupt value

def sdSysG2DmaGetSoftInterrupt(t):
    k = _k('sdSysG2DmaGetSoftInterrupt')
    t.ret = 'r0'
    if k % 4 == 0:
        _no_state(t)
        return [t.buf(4)]
    _state(t)
    if k % 4 == 1:
        return [0]
    return [t.buf(4)]


def sdSysG2DmaSetSoftInterrupt(t):
    k = _k('sdSysG2DmaSetSoftInterrupt')
    t.ret = 'r0'
    if k % 3 == 0:
        _no_state(t)
    else:
        _state(t)
    return [t.u32(0, M)]


# ---------------------------------------------------------------- the host command queue

def sdSysHostCmdBufFlush(t):
    k = _k('sdSysHostCmdBufFlush')
    t.ret = 'r0'
    mode = (0, 1, 2, 3, 1, 2)[k % 6]
    count = (-1, 0, 2, 3, 1, 2, 0)[k // 6 % 7]
    if k == 24:                     # a count with bit 23 set (mode 0 sends once): the sign of the word at +0x17 differs
        count = 0x800000
    busy = BUSY if k % 2 == 0 else NO_ENOUGH
    st = _state(t, {0x18: count & M})
    _host_cmd_server(t, st, busy)
    return [mode]


def sdSysHostCmdOnce(t):
    k = _k('sdSysHostCmdOnce')
    t.ret = 'r0'
    st = _state(t)
    _host_cmd_server(t, st, 0 if k % 2 else NO_ENOUGH)
    return []


# ---------------------------------------------------------------- the servers, run each vertical blank

def sdSysServer(t):
    k = _k('sdSysServer')
    t.ret = 'r0'
    st = _state(t, running=1 if k % 3 else 0)
    _host_cmd_server(t, st, 0)
    _recorder(t, MEMBLK_SERVER, '', 0, 3)
    if k % 3 == 2:
        _no_state(t)
    return []


def sdSysVsyncServer(t):
    k = _k('sdSysVsyncServer')
    t.ret = None
    if k % 3 == 0:
        _no_state(t)
        st = 0
    else:
        st = _state(t, running=1 if k % 3 == 1 else 0)
    if st:
        _host_cmd_server(t, st, 0)
    _recorder(t, MEMBLK_SERVER, '', 0, 3)
    _recorder(t, MIDI_SERVER, '', 0, 4)
    _recorder(t, SHOT_SERVER, '', 0, 5)
    _recorder(t, PSTM_SERVER, '', 0, 6)
    return []


# ---------------------------------------------------------------- the callback and the slot numbers

def sdSysSetErrCallback(t):
    k = _k('sdSysSetErrCallback')
    t.ret = 'r0'
    if k % 2 == 0:
        _no_state(t)
    else:
        _state(t, {0xC88: 0})
    return [t.u32(0, M)]


def sdSysSetSlotNum(t):
    k = _k('sdSysSetSlotNum')
    t.ret = 'r0'
    # (state, running, midi, shot, pstm, the queue's return)
    cases = [(1, 1, 44, 20, 0, 0), (1, 1, 0, 0, 0, 0), (1, 1, 0x40, 0, 0, 0), (1, 1, 0, 0x40, 0, NO_ENOUGH),
             (1, 1, 0, 0, 0x10, 0), (1, 1, 0x41, 0, 0, 0), (1, 1, -1, 0, 0, 0), (1, 1, 1, 1, -1, 0),
             (1, 1, 0x20, 0x20, 1, 0), (1, 1, 0x30, 0x10, 0x10, 0), (1, 1, 1, -1, 0, 0), (1, 1, 0, 0, 0x11, 0),
             (0, 0, 1, 2, 3, 0), (1, 0, 1, 2, 3, 0)]
    state, running, midi, shot, pstm, ret = cases[k % len(cases)]
    if state:
        _state(t, running=running)
    else:
        _no_state(t)
    c = _Calls(t)
    c.replace(CMD_QUEUE, 'p', ret, 7, mem=((0, 2, 0, 1),))
    return [midi, shot, pstm]


# ---------------------------------------------------------------- the library's start and finish

def sdSysFinish(t):
    k = _k('sdSysFinish')
    t.ret = 'r0'
    if k % 3 == 0:
        _no_state(t)
    else:
        _state(t, running=1 if k % 3 == 1 else 0)
    _recorder(t, DRV_FINISH, '', 0, 8)
    _recorder(t, ARM7_RESET, '', 0, 9)
    _recorder(t, SND_MEM_CLEAR, 'ii', 0, 10)
    _recorder(t, FUN_C504, 'i', 0, 11)
    _recorder(t, FUN_A9B4, 'i', 0, 12)
    return []


def sdSysInit(t):
    k = _k('sdSysInit')
    t.ret = 'r0'
    t.poke32(RUNNING, 0)
    t.poke32(STATE, 0)
    _recorder(t, MEMBLK_INIT, 'iiii', 0, 13)
    _recorder(t, MEMBLK_QUEUE_INIT, 'ii', 0, 14)
    _recorder(t, PRIM_BUF_INIT, 'p', 0, 15)
    _recorder(t, BUF2_INIT, 'pi', 0, 16)
    _recorder(t, MODULE_REF_INIT, '', 0, 17)
    _recorder(t, MEMBLK_TRANSFER, 'i', 0, 18)
    _recorder(t, MEMBLK_CREATE, 'p', 0, 19)
    return []


def sdUtilCalculationFade(t):
    k = _k('sdUtilCalculationFade')
    t.ret = 'r0'
    out = t.buf(4)
    start = t.u32(0, 0x10000)
    end = t.u32(0, 0x10000)
    if k % 5 == 0:
        _no_state(t)
        return [start, end, t.u32(16, 4000), out]
    _state(t, {0xC88: 0})
    time = (t.u32(16, 4000), -t.u32(16, 4000), t.u32(16, 4000), -16, t.u32(4000, 9000))[k % 5]
    return [start, end, time & M, out]
