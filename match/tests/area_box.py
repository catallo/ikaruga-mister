"""tests for match/src/area_box.c (tools/difftest.py; match/GUIDE.md says how they are written). area_add and task_end are
recorders (the probe and the end are noted); box_init and the task's maker are the game's own; the stage position is
poked."""
import struct

from model import _Calls

FRAME_TIME = 0x8C200DF4            # DAT_8c200df4: the frame's time (outside the program image: poked)

STAGE_POS = 0x8C1E7D64
_CALLS = [0]


def _a(name):
    from main import _addr
    return _addr(name)


def _box(t, maxy):
    """a box's area (its flags, count and points as box_init makes them: here junk) with maxy"""
    b = bytearray(t.rng.getrandbits(8) for _ in range(0x18))
    struct.pack_into('<f', b, 0x10, maxy)
    return bytes(b)


def area_box_step(t):
    """a box: the stage before or past 420, the height at -80 or above or below, above or below its box's top"""
    c = _Calls(t)
    c.replace(_a('area_add'), 'pp', tag=1)
    c.replace(_a('task_end'), 'p', 0, tag=2)
    _CALLS[0] += 1
    n = _CALLS[0]
    t.pokef(STAGE_POS, (300.0, 420.0, 421.0, 300.0)[n % 4])
    t.pokef(FRAME_TIME, t.rng.uniform(0.05, 0.5))
    y = (-100.0, -80.0, -79.0, -60.0, -30.0, 10.0)[n % 6]
    maxy = t.rng.choice((-40.0, -20.0, 0.0, 30.0))
    if t.u32(0, 2) == 0:
        # exactly at the limit once the frame's rise is added (-20.5 + 0.5 = -20 = -40 - (-20)): not above it
        t.pokef(FRAME_TIME, 0.5)
        y, maxy = -20.5, -20.0
    b = bytearray(t.rng.getrandbits(8) for _ in range(0x24))
    struct.pack_into('<2f', b, 0, 0.0, y)
    b[0x0C:0x24] = _box(t, maxy)
    t.ret = None
    return [t.bytes(bytes(0x18) + bytes(b)) + 0x18]


def area_box_make(t):
    """a box's record: its height and kind (0 to 5, and others that make none)"""
    s = bytearray(t.rng.getrandbits(8) for _ in range(0x40))
    struct.pack_into('<f', s, 4, t.rng.uniform(-100, 100))
    s[0x38] = t.u32(0, 6)
    t.ret = None
    return [t.bytes(bytes(s))]
