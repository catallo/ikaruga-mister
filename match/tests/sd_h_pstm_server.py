"""tests for match/src/sd_h_pstm_server.c (tools/difftest.py; match/GUIDE.md says how they are written).

The PCM stream ports' server. The library's state (sd_state, 8C12E430) has the PSTM area at its first word (sixteen works
of 0x70 bytes at +0x2060, each with its server flag at +0x20CC: random, mostly set) and the port table at +4 (sixteen
records of 0x2A0 bytes: the slot count at +8, and for each of four slots a volume, pan and pitch: target, current value
and step, set so that the steps often reach their targets). sdPstmOnMemServer (the sound memory's part, its error ends the
server), the driver's set routines (sdDrvPstmSetVol, sdDrvPstmSetPan, sdDrvPstmSetPitch) and the error trap are recorders
(model.py's _Calls). The path is chosen by the call's number (_k): no state, the sound memory's part refused on one call
in twelve, and the rest with the flags and counts random."""
import struct

from common import ARENA
from model import _Calls

M = 0xFFFFFFFF
STATE = 0x8C12E430
SYS_ERR = 0x8C064510
ON_MEM_SERVER = 0x8C061D5C
DRV_VOL, DRV_PAN, DRV_PITCH = 0x8C05E4E8, 0x8C05E338, 0x8C05E3F8
COUNTS = {}

# the callees as recorders: the work's address (by value), the slot and the value (bytes; the pitch a halfword)
SIGS = {'sdPstmOnMemServer': 'p>i', 'sdDrvPstmSetVol': 'pcc>i', 'sdDrvPstmSetPan': 'pcc>i',
        'sdDrvPstmSetPitch': 'pch>i', 'sdSysErrTrap': 'ii'}

# the instructions no run here reaches, with the reason (match/GUIDE.md)
UNREACHED = {}

BUSY = 0x0B000003


def _k(name, n=25):
    """the number of this call of the routine's test, modulo n"""
    c = COUNTS.get(name, 0)
    COUNTS[name] = c + 1
    return c % n


def _area(t):
    """the PSTM area: 0x2800 bytes, the server flags (+0x20CC, 0x70 apart) set mostly"""
    base = t.buf(0x2800)
    o = base - ARENA
    for i in range(16):
        struct.pack_into('<I', t.mem, o + 0x20CC + 0x70 * i, 1 if t.u32(0, 9) else 0)
    return base


def _records(t):
    """the port table: sixteen records (0x2A0 bytes): the slot count at +8 (-1 to 4), and for each of the four slots the
    volume, pan and pitch (+0x8C, +0x10C, +0x18C, the slot's field at +0, +4, +0x18): a target, a current value near it
    and a step (zero, or up or down, some to pass the target)"""
    base = t.buf(16 * 0x2A0)
    o = base - ARENA
    steps = (0, 0, 0x40, -0x40, 0x100, -0x100, 0x300, -0x300, 0x1000, -0x1000)
    for p in range(16):
        r = o + p * 0x2A0
        t.mem[r + 8] = t.rng.choice((0xFF, 0, 1, 2, 3, 4)) & 0xFF
        for j in range(4):
            for f in (0, 4, 0x18):
                tgt = t.rng.randint(-0x3000, 0x3000)
                cur = tgt + t.rng.randint(-0x200, 0x200)
                step = t.rng.choice(steps)
                if t.rng.random() < 0.2:
                    cur = tgt
                elif t.rng.random() < 0.25:
                    cur = tgt - step            # the step lands exactly on the target
                struct.pack_into('<i', t.mem, r + 0x8C + 0x20 * j + f, tgt)
                struct.pack_into('<i', t.mem, r + 0x10C + 0x20 * j + f, cur)
                struct.pack_into('<i', t.mem, r + 0x18C + 0x20 * j + f, step)
    return base


def _state(t):
    """the library's state: 0xD00 bytes of junk, its PSTM area at the first word and the port table at +4"""
    st = t.buf(0xD00)
    t.poke32(STATE, st)
    struct.pack_into('<I', t.mem, st - ARENA, _area(t) & M)
    struct.pack_into('<I', t.mem, st - ARENA + 4, _records(t) & M)
    return st


def _recorders(t, on_mem_ret):
    c = _Calls(t)
    c.replace(ON_MEM_SERVER, 'p>i', on_mem_ret, 1)
    c.replace(DRV_VOL, 'pcc>i', 0, 2)
    c.replace(DRV_PAN, 'pcc>i', 0, 3)
    c.replace(DRV_PITCH, 'pch>i', 0, 4)
    c.replace(SYS_ERR, 'ii', 0, 5)


def sdPstmServer(t):
    k = _k('sdPstmServer')
    t.ret = 'r0'
    if k % 6 == 0:
        t.poke32(STATE, 0)
        _recorders(t, 0)
        return []
    _state(t)
    _recorders(t, BUSY if k % 12 == 5 else 0)
    return []
