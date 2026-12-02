"""tests for match/src/sd_h_pstm_set.c (tools/difftest.py; match/GUIDE.md says how they are written).

A PCM stream port's pan, pitch and volume. The library's state (sd_state, 8C12E430) has its port table at +4 (sixteen
records of 0x2A0 bytes, each with its slot count at +9 and the slots' targets, values and steps set at random), and the
handle is a work whose first byte is the port number. sdUtilCalculationFade runs as the game's code. The driver's set
routines (sdDrvPstmSetPan, sdDrvPstmSetPitch, sdDrvPstmSetVol: the sound driver's commands) and the error trap are
recorders (model.py's _Calls): they log their arguments and return what the test chooses. The path is chosen by the
call's number (_k): no state, a null handle, a slot out of range (or a negative fade for the pitch, whose check is
first), a negative fade, a zero fade, positive fades, and a driver that refuses."""
import struct

from common import ARENA
from model import _Calls

M = 0xFFFFFFFF
STATE = 0x8C12E430
SYS_ERR = 0x8C064510
COUNTS = {}

# the driver's set routines (sd_b_drv.c) and the error trap, as recorders: the port's handle (a pointer, compared by
# value), the slot and the value (bytes, or a halfword for the pitch), and the result the driver gives back
SIGS = {'sdDrvPstmSetPan': 'pcc>i', 'sdDrvPstmSetPitch': 'pch>i', 'sdDrvPstmSetVol': 'pcc>i', 'sdSysErrTrap': 'ii'}
DRV = {'sdPstmSetPan': (0x8C05E338, 'pcc>i'), 'sdPstmSetPitch': (0x8C05E3F8, 'pch>i'),
       'sdPstmSetVol': (0x8C05E4E8, 'pcc>i')}

# the instructions no run here reaches, with the reason (match/GUIDE.md)
UNREACHED = {}

BUSY = 0x0B000003


def _k(name, n=25):
    """the number of this call of the routine's test, modulo n"""
    c = COUNTS.get(name, 0)
    COUNTS[name] = c + 1
    return c % n


def _records(t, equal=False):
    """the port table: sixteen records (0x2A0 bytes), each with a slot count (-1 to 6) and four slots whose targets,
    values and steps are random; some slots have their value at the target (no fade step), all of them when equal"""
    base = t.buf(16 * 0x2A0)
    o = base - ARENA
    for p in range(16):
        r = o + p * 0x2A0
        t.mem[r + 9] = t.rng.choice((0xFF, 0, 1, 2, 3, 4, 5, 6)) & 0xFF
        for i in range(4):
            for f in (0, 4, 0x18):
                tgt = t.rng.randint(-0x3000, 0x3000)
                cur = tgt if equal or t.rng.random() < 0.25 else t.rng.randint(-0x3000, 0x3000)
                step = t.rng.choice((0, 0, 0x40, -0x40, 0x100, -0x100))
                struct.pack_into('<i', t.mem, r + 0x8C + 0x20 * i + f, tgt)
                struct.pack_into('<i', t.mem, r + 0x10C + 0x20 * i + f, cur)
                struct.pack_into('<i', t.mem, r + 0x18C + 0x20 * i + f, step)
    return base


def _state(t, equal=False):
    """the library's state: 0xD00 bytes of junk, its port table at +4 (the records above)"""
    st = t.buf(0xD00)
    t.poke32(STATE, st)
    struct.pack_into('<I', t.mem, st - ARENA + 4, _records(t, equal) & M)
    return st


def _handle(t, port):
    """a handle: a work (0x70 bytes) whose first byte is the port number"""
    h = t.buf(0x70)
    t.mem[h - ARENA] = port & 0xFF
    return h


def _pin(t, handle, name, value):
    """slot 0's current value (of the routine's field) set to the value the call gives, shifted up 8 bits"""
    st = next(a for (w, a) in t.pokes if w == STATE)
    recs = struct.unpack_from('<I', t.mem, st - ARENA + 4)[0]
    rec = recs - ARENA + t.mem[handle - ARENA] * 0x2A0
    if name == 'sdPstmSetPitch':
        v, off = ((value & 0xFFFF) ^ 0x8000) - 0x8000, 0x10C + 0x18
    else:
        v, off = ((value & 0xFF) ^ 0x80) - 0x80, 0x10C + (0 if name == 'sdPstmSetVol' else 4)
    struct.pack_into('<i', t.mem, rec + off, v << 8)
    t.mem[rec + 9] = 4                          # the slot is in the port's range
    return recs


def _trap(t):
    c = _Calls(t)
    c.replace(SYS_ERR, 'ii', 0, 1)


def _run(t, name):
    k = _k(name)
    t.ret = 'r0'
    addr, sig = DRV[name]
    path = k % 8
    _trap(t)
    c = _Calls(t)
    ret = BUSY if path == 7 and k % 16 == 7 else 0
    c.replace(addr, sig, ret, 2)
    slot_pick = (-1, 0, 1, 2, 3)[k % 5]
    if path == 0:
        t.poke32(STATE, 0)
        handle = _handle(t, t.u32(0, 15))
        slot, fade = slot_pick, t.u32(0, 300)
    elif path == 1:
        _state(t)
        handle = 0
        slot, fade = slot_pick, t.u32(0, 300)
    else:
        _state(t, equal=path == 6)
        handle = _handle(t, t.u32(0, 15))
        slot = (4, -2, 9)[k % 3] if path == 2 else slot_pick
        fade = t.u32(M - 3, M) if path == 3 else (0 if path == 4 else t.u32(1, 300) if path != 6 else t.u32(4000, 9000))
        if path == 2 and name == 'sdPstmSetPitch':
            fade = t.u32(0, 300)
    value = (t.u32(0, M) if t.u32(0, 1) else t.u32(0, 255) - 128) & M
    if path == 6 and handle:
        # the current value of the slot is the new value shifted up 8 bits: the step the fade gives is then 0
        recs = _pin(t, handle, name, value)
    return [handle, slot & 0xFF, value, fade] if name != 'sdPstmSetPitch' else [handle, slot & 0xFF, value & 0xFFFF, fade]


def sdPstmSetPan(t):
    return _run(t, 'sdPstmSetPan')


def sdPstmSetPitch(t):
    return _run(t, 'sdPstmSetPitch')


def sdPstmSetVol(t):
    return _run(t, 'sdPstmSetVol')
