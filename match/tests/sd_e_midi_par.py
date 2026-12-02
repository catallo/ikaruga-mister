"""tests for match/src/sd_e_midi_par.c (tools/difftest.py; match/GUIDE.md says how they are written).

The state (sd_state) has the trap's callback zero. sdUtilCalculationFade (8C064AA4) and the driver's pan and volume
(sdDrvMidiSetPan 8C05E1C4, sdDrvMidiSetVol 8C05E2C0) are recorders: the fade's step is the word the test chooses, and
the driver's result is the test's. The port's record is a junk buffer with its fields set by the routine."""
import struct

from common import ARENA
from model import _Calls

M = 0xFFFFFFFF
STATE, RUNNING = 0x8C12E430, 0x8C12E42C
FADE, DRV_PAN, DRV_VOL, DRV_SPEED = 0x8C064AA4, 0x8C05E1C4, 0x8C05E2C0, 0x8C05E13C
COUNTS = {}

# the instructions no run here reaches, with the reason (match/GUIDE.md)
UNREACHED = {}


def _k(name, n=25):
    """the number of this call of the routine's test, modulo n: the 25 calls take the cases in turn"""
    c = COUNTS.get(name, 0)
    COUNTS[name] = c + 1
    return c % n


def _state(t):
    """the library's state: 0xD00 bytes of junk with the trap's callback (+0xC88) zero; sd_state and the running flag set"""
    st = t.buf(0xD00)
    struct.pack_into('<I', t.mem, st - ARENA + 0xC88, 0)
    t.poke32(STATE, st)
    t.poke32(RUNNING, 1)
    return st


def _no_state(t):
    t.poke32(STATE, 0)
    t.poke32(RUNNING, 0)


def _port(t, k):
    """a port's record: 0x80 bytes of junk (the routine sets its fields)"""
    return t.buf(0x80)


def _fade_and_drv(t, k, drv):
    """sdUtilCalculationFade writes the step (0, 0x100 or -0x100) into the record's step word; the driver's result"""
    step = (0, 0x100, -0x100)[k % 3]
    c = _Calls(t)
    c.replace(FADE, 'iiip', 0, 60, put=((3, [step & M]),))
    c.replace(drv, 'pi', (0, 0, 0x0B000003)[k % 3], 61)


# ---------------------------------------------------------------- the pan and the volume, with a fade

def sdMidiSetPan(t):
    k = _k('sdMidiSetPan')
    t.ret = 'r0'
    if k % 5 == 0:
        _no_state(t)
    else:
        _state(t)
    h = 0 if k % 6 == 1 else _port(t, k)
    _fade_and_drv(t, k, DRV_PAN)
    return [h, t.u32(0, 255), (0, -3, 5, 0, 200)[k % 5] & M]


def sdMidiSetVol(t):
    k = _k('sdMidiSetVol')
    t.ret = 'r0'
    if k % 5 == 0:
        _no_state(t)
    else:
        _state(t)
    h = 0 if k % 6 == 1 else _port(t, k)
    _fade_and_drv(t, k, DRV_VOL)
    return [h, t.u32(0, 255), (0, -3, 5, 0, 200)[k % 5] & M]


def sdMidiSeqSetSpeed(t):
    k = _k('sdMidiSeqSetSpeed')
    t.ret = 'r0'
    if k % 5 == 0:
        _no_state(t)
    else:
        _state(t)
    h = 0 if k % 6 == 1 else _port(t, k)
    _fade_and_drv(t, k, DRV_SPEED)
    return [h, t.u32(0, 0xFFFF), (0, -3, 5, 0, 200)[k % 5] & M]
