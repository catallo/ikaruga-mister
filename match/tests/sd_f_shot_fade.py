"""tests for match/src/sd_f_shot_fade.c (tools/difftest.py; match/GUIDE.md says how they are written).

sdShotSetPan and sdShotSetVol keep the level in the port's record and fade it with sdUtilCalculationFade (8C064AA4,
pure arithmetic: run as the game's code), then send the level to the driver: sdDrvShotSetPan (8C05E5A8) and
sdDrvShotSetVol (8C05E6A4) are recorders (model.py's _Calls) that note the handle and the level and return what the test
chooses. sdSysErrTrap (8C064510) is a recorder too. The library's state (sd_state, 8C12E430) is junk with a pointer to it
set; the port handle is a junk record. The path is chosen by the call's number (_k): no state, a null handle, a negative
fade time, an immediate level (the driver done or refused), a fade (to a level above or below zero)."""
import struct

from common import ARENA
from model import _Calls

M = 0xFFFFFFFF
STATE = 0x8C12E430
SYS_ERR = 0x8C064510
DRV_PAN, DRV_VOL = 0x8C05E5A8, 0x8C05E6A4
COUNTS = {}

# the instructions no run here reaches, with the reason (match/GUIDE.md)
UNREACHED = {}


def _k(name, n=25):
    """the number of this call of the routine's test, modulo n"""
    c = COUNTS.get(name, 0)
    COUNTS[name] = c + 1
    return c % n


def _state(t):
    """the library's state: 0xD00 bytes of junk, its address in sd_state"""
    st = t.buf(0xD00)
    t.poke32(STATE, st)
    return st


def _trap(t):
    c = _Calls(t)
    c.replace(SYS_ERR, 'ii', 0, 1)


def _fade_case(t, k, drv, start_off):
    """the shared shape of the pan and the volume: drv is the driver's routine, start_off the record's field the level
    now is kept in (+0x28 pan, +0x24 volume). A fade from a level that is already the target (the step 0) is one case"""
    t.ret = 'r0'
    _trap(t)
    h = t.buf(0x80)
    pan = (-128, 127, -1, 0, 3, -70)[k % 6]
    level = pan & M
    case = k % 6
    if case == 0:
        t.poke32(STATE, 0)
        return [h, level, 0]
    _state(t)
    if case == 1:
        return [0, level, 0]
    if case == 2:
        return [h, level, -(k % 7 + 1) & M]
    if case == 3:
        c = _Calls(t)
        c.replace(drv, 'pi>i', (0, 0x0B000001)[k // 6 % 2], 7)
        return [h, level, 0]
    c = _Calls(t)
    c.replace(drv, 'pi>i', 0 if case == 4 else 0x0B000003, 7)
    if case == 4:
        # the fade starts at the target: its step is 0
        struct.pack_into('<i', t.mem, h - ARENA + start_off, pan << 8)
        return [h, level, t.rng.randint(1, 0x2000)]
    if (k // 6) % 2:
        # a fade from the record's own level (junk): its step is not 0
        return [h, level, t.rng.randint(1, 0x2000)]
    # a fade from 5 short of the target: the step is 0 too (the difference is under the time's sixteenth), so the
    # level stays 5 short
    struct.pack_into('<i', t.mem, h - ARENA + start_off, (pan << 8) + 5)
    return [h, level, 0x2000]


def sdShotSetPan(t):
    return _fade_case(t, _k('sdShotSetPan'), DRV_PAN, 0x28)


def sdShotSetVol(t):
    return _fade_case(t, _k('sdShotSetVol'), DRV_VOL, 0x24)
