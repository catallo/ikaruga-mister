"""tests for match/src/boss2_near_task.c (tools/difftest.py; match/GUIDE.md says how they are written). The piece's
callees that draw, burst, sound or make tasks are shallow: noted with their arguments and given back what the test
chooses (_Calls). The piece's step is either a recorder that answers 0 or 1, or the game's own fall (boss2_near_fall)."""
import struct

from common import ARENA
from model import _Calls

TASK_CREATE = 0x8C079314
PART_MAKE = 0x8C093C3C
HIT_MARKER_MAKE = 0x8C0A68F0
BOX_INIT = 0x8C08B00C
STAGE_BAR_SET, KILL_FX, SND_SHOT_PLAY = 0x8C08FF98, 0x8C0904D0, 0x8C07E1B0
TASK_END, MOTION_STEP, AREA_ADD = 0x8C079474, 0x8C07CC64, 0x8C08B0A4
FALL = 0x8C0AB1A8
NEAR_MAKE, NEAR_INIT = 0x8C0AB0FC, 0x8C0AB1D4
SPEC_DATA = 0x8C0E8A30
SIGS = {
    'task_create': 'ppii>p', 'task_end': 'p', 'njPushMatrixEx': '', 'njPopMatrixEx': '', 'part_make': 'ppiii',
    'hit_marker_make': 'ppppf', 'box_init': 'ppi', 'stage_bar_set': 'p', 'kill_fx': 'ippifi',
    'snd_shot_play': 'pi>i', 'motion_step': 'iiipf>i', 'area_add': 'pp', 'area_probe': 'p>i',
}
_CALLS = [0]


def _next():
    """which of the 25 calls this is"""
    _CALLS[0] += 1
    return _CALLS[0] % 25


def _near(t, hp=1, culled=0, y=0.0, vel=(0.0, -0.1, 0.0), step=0, frame=0.0, speed=1.0, state=0):
    """a near piece's work (its 0x18-byte header before it): the fields set, the rest junk. Returns its address."""
    b = bytearray(t.rng.getrandbits(8) for _ in range(0x18 + 0xD4 + 0x20))
    o = 0x18
    struct.pack_into('<3f', b, o + 4, t.rng.uniform(-30, 30), y, t.rng.uniform(-30, 30))
    struct.pack_into('<3f', b, o + 0x10, *vel)
    struct.pack_into('<3i', b, o + 0x1C, 0, t.rng.choice((0, 0x1000, -0x2000)), t.rng.randint(-0x8000, 0x7FFF))
    struct.pack_into('<H', b, o + 0x30, hp)
    b[o] = culled
    b[o + 0x68] = state
    struct.pack_into('<f', b, o + 0x6C, frame)
    struct.pack_into('<f', b, o + 0x70, speed)
    struct.pack_into('<I', b, o + 0xCC, step)
    base = t.bytes(bytes(b))
    struct.pack_into('<I', t.mem, base - ARENA + o + 0xD0, base + o + 0xD4)
    return base + o


# -- boss2_near_fall ------------------------------------------------------------------------------------------
def boss2_near_fall(t):
    t.ret = 'r0'
    k = _next() - 1
    # below 0 and culled ends it (1); below 0 and not culled, or above 0, goes on (0) with the height down by vel.y
    y = (-2.0, -0.5, 0.0, 3.0, -7.0)[k % 5]
    culled = (1, 0, 1, 0, 0)[k % 5]
    if k % 5 != 2:                  # exactly 0 once: the piece is at the line (not below it)
        y += t.rng.uniform(-0.01, 0.01)
    return [_near(t, culled=culled, y=y, vel=(0.0, t.rng.uniform(-1, 1), 0.0))]


# -- boss2_near_init ------------------------------------------------------------------------------------------
def boss2_near_init(t):
    t.ret = None
    k = _next() - 1
    spec = t.buf(0x40)
    return [_near(t, vel=(1.0, 2.0, 3.0), step=FALL if k % 2 else 0), spec]


# -- boss2_near_update ----------------------------------------------------------------------------------------
def boss2_near_update(t):
    t.ret = None
    k = _next() - 1
    c = _Calls(t)
    c.replace(STAGE_BAR_SET, 'p')
    c.replace(KILL_FX, 'ippifi')
    c.replace(SND_SHOT_PLAY, 'pi>i', ret=5)
    c.replace(TASK_END, 'p')
    c.replace(MOTION_STEP, 'iiipf>i', ret=t.rng.randint(0, 1))
    c.replace(AREA_ADD, 'pp')
    # the step: a recorder answering 0 (go on) or 1 (end), or the game's own fall
    step = (FALL, c.recorder('p', ret=1), c.recorder('p', ret=0), c.recorder('p', ret=0))[k % 4]
    hp = 0 if k % 5 == 4 else t.rng.randint(1, 9)
    y = (10.0, 50.0, 37.4, 80.0)[k % 4]
    w = _near(t, hp=hp, y=y, vel=(0.0, 0.0, 0.0), step=step, frame=t.rng.uniform(0, 40), speed=1.0)
    return [w]


# -- boss2_near_make ------------------------------------------------------------------------------------------
def boss2_near_make(t):
    t.ret = 'r0'
    k = _next() - 1
    arm = t.buf(0x18 + 0xD4 + 0x40) + 0x18
    c = _Calls(t)
    c.replace(TASK_CREATE, 'ppii>p', ret=0 if k % 6 == 5 else arm)
    c.replace(PART_MAKE, 'ppiii')
    c.replace(HIT_MARKER_MAKE, 'ppppf')
    c.replace(BOX_INIT, 'ppi')
    spec = t.buf(0x40)
    return [spec, t.rng.choice((0, 0x40))]


# -- boss2_near_spawn -----------------------------------------------------------------------------------------
def boss2_near_spawn(t):
    t.ret = 'r0'
    k = _next() - 1
    arm = t.buf(0x18 + 0xD4 + 0x40) + 0x18
    c = _Calls(t)
    c.replace(NEAR_MAKE, 'pi>p', ret=0 if k % 4 == 3 else arm)
    spec = t.buf(0x40)
    return [spec]
