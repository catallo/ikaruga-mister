"""tests for match/src/sd_f_shot_server.c (tools/difftest.py; match/GUIDE.md says how they are written).

sdShotServer steps the fades of the one-shot ports: each running port's record (0x70 bytes, in the library's port table
that sd_state's first word points to) moves its volume, pan and pitch towards their targets, and tells the driver the
level when its upper bits change. The driver's routines (sdDrvShotSetVol 8C05E6A4, sdDrvShotSetPan 8C05E5A8,
sdDrvShotSetPitch 8C05E620) are recorders (model.py's _Calls), one log each, which note the port and the level; the
routine returns nothing (sd2_sys.h declares it void). sdSysErrTrap (8C064510) is a recorder for the no-state path. The
table's 64 records are filled by the call's random draw: running or not, the targets, the levels and the steps (zero, up,
down, large), so each fade stops at its target from either side, and each level is sent or not."""
import struct

from common import ARENA
from model import _Calls

M = 0xFFFFFFFF
STATE = 0x8C12E430
SYS_ERR = 0x8C064510
DRV_VOL, DRV_PAN, DRV_PITCH = 0x8C05E6A4, 0x8C05E5A8, 0x8C05E620
COUNTS = {}

# the instructions no run here reaches, with the reason (match/GUIDE.md)
UNREACHED = {}


def _k(name, n=25):
    """the number of this call of the routine's test, modulo n"""
    c = COUNTS.get(name, 0)
    COUNTS[name] = c + 1
    return c % n


def _put(t, off, v):
    struct.pack_into('<i', t.mem, off, v)


def _table(t):
    """the port table: 0x2600 bytes of junk, with the 64 records filled and the state pointing at it"""
    tbl = t.buf(0x2600)
    o = tbl - ARENA
    for i in range(64):
        r = o + 0x460 + 0x70 * i
        t.mem[r:r + 0x70] = bytes(t.rng.randrange(256) for _ in range(0x70))   # the fields not used stay junk
        _put(t, r + 0x6C, 1 if t.rng.random() < 0.85 else t.rng.choice((0, 2, 0x100)))
        for tgt, cur, step in ((4, 0x24, 0x44), (8, 0x28, 0x48), (0x1C, 0x3C, 0x5C)):
            target = t.rng.randint(-0x7F00, 0x7F00)
            level = target + t.rng.choice((0, 5, -5, 0x180, -0x180, 0x2000, -0x2000, 0x7000, -0x7000))
            _put(t, r + tgt, target)
            _put(t, r + cur, level)
            s = t.rng.choice((0, 0, 0x100, -0x100, 3, -3, 0x7000, -0x7000, 0x40, -0x40, 0x1000000))
            _put(t, r + step, s)
            if s == 0x1000000:
                t.mem[r + 0x43] = 0     # the step's own bytes are 0 below its top byte: the word at +0x43 is 0 too
    st = t.buf(0xD00)
    struct.pack_into('<I', t.mem, st - ARENA, tbl)
    t.poke32(STATE, st)


def sdShotServer(t):
    k = _k('sdShotServer')
    t.ret = None
    c = _Calls(t)
    c.replace(SYS_ERR, 'ii', 0, 1)
    if k % 4 == 0:
        t.poke32(STATE, 0)
        return []
    _table(t)
    # one log for each driver routine: the port's record and the level it is sent
    for addr, tag in ((DRV_VOL, 2), (DRV_PAN, 3), (DRV_PITCH, 4)):
        d = _Calls(t)
        d.replace(addr, 'pi>i', 0, tag)
    return []
