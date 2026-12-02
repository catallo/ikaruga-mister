"""tests for match/src/sd_k_midi_server.c (tools/difftest.py; match/GUIDE.md says how they are written).

The library's state (sd_state, 8C12E430) is built in the test's memory: its work area (+0, the pointer to the work area
of 0x480 bytes) with the eight port blocks (port i at +0xE0 + 0x70 i) set by the call's number: which ports are open,
each ramp's level, current value and step. The four driver routines the server calls (sdDrvMidiSetVol, sdDrvMidiSetPan,
sdDrvMidiSeqSetSpeed, sdDrvMidiSetPitch) are recorders (model.py's _Calls): they log the port and the value they are
given and return 0. The error trap (sdSysErrTrap) is a recorder too. The server itself runs as the game's code."""
import struct

from common import ARENA
from model import _Calls

M = 0xFFFFFFFF
STATE = 0x8C12E430
SYS_ERR = 0x8C064510
DRV_VOL, DRV_PAN, DRV_SPEED, DRV_PITCH = 0x8C05E2C0, 0x8C05E1C4, 0x8C05E13C, 0x8C05E23C
COUNTS = {}

# the instructions no run here reaches, with the reason (match/GUIDE.md)
UNREACHED = {}

# the four ramps of a port: (level, current, step) offsets, in the order the server steps them
RAMPS = ((0x04, 0x24, 0x44), (0x08, 0x28, 0x48), (0x20, 0x40, 0x60), (0x1C, 0x3C, 0x5C))


def _k(name, n=25):
    """the number of this call of the routine's test, modulo n: the 25 calls take the cases in turn"""
    c = COUNTS.get(name, 0)
    COUNTS[name] = c + 1
    return c % n


def _w(t, addr, off, v):
    """a 32-bit word of the memory at addr + off"""
    struct.pack_into('<I', t.mem, addr - ARENA + off, v & M)


def _state(t, k):
    """the library's state with its work area (the eight port blocks) set by the call's number; on every 5th call the
    state is missing (NO_INIT)"""
    if k % 5 == 0:
        t.poke32(STATE, 0)
        return
    st = t.buf(0xD00)
    work = t.buf(0x480)
    _w(t, st, 0, work)
    t.poke32(STATE, st)
    for i in range(8):
        port = work + 0xE0 + 0x70 * i
        _w(t, port, 0x6C, (1, 1, 1, 0, 2)[(k + i) % 5])          # open (1) or not
        for lev, cur, step in RAMPS:
            level = t.u32(0, 0x40000) - 0x20000
            # the current value near the level (so the ramp crosses it) or anywhere
            if t.rng.random() < 0.5:
                value = level + t.u32(0, 0x400) - 0x200
            else:
                value = t.u32(0, 0x40000) - 0x20000
            _w(t, port, lev, level)
            _w(t, port, cur, value)
            _w(t, port, step, t.rng.choice((0, 0x40, -0x40, 0x100, -0x100, 0x7000, -0x7000, 0x1234, -0x1234)))


def sdMidiServer(t):
    k = _k('sdMidiServer')
    t.ret = 'r0'
    c = _Calls(t)
    c.replace(SYS_ERR, '-i', 0, 1)
    c.replace(DRV_VOL, 'pc', 0, 2)
    c.replace(DRV_PAN, 'pc', 0, 3)
    c.replace(DRV_SPEED, 'ph', 0, 4)
    c.replace(DRV_PITCH, 'ph', 0, 5)
    _state(t, k)
    return []
