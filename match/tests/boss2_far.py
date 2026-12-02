"""tests for match/src/boss2_far.c (tools/difftest.py; match/GUIDE.md says how they are written). The draw is shallow
(its matrix calls, its models and the camera's distance noted with their arguments); the update's callees are replaced
by recorders (_Calls) and its step is a recorder answering 0 or 1; the make's task, part, marker and box callees are
recorders too, so the make runs on a made work."""
import struct

from common import ARENA
from model import _Calls

CAM = 0x8C1E7E90
TASK_CREATE = 0x8C079314
PART_MAKE = 0x8C093C3C
HIT_MARKER_MAKE = 0x8C0A68F0
BOX_INIT = 0x8C08B00C
STAGE_BAR_SET, KILL_FX_B, SND_SHOT_PLAY = 0x8C08FF98, 0x8C090568, 0x8C07E1B0
TASK_END, AREA_ADD = 0x8C079474, 0x8C08B0A4
MAKE = 0x8C0AB3E0
SIGS = {
    'njPushMatrixEx': '', 'njPopMatrixEx': '', 'njTranslate': 'ifff', 'njRotateX': 'pi', 'njRotateY': 'pi',
    'njRotateZ': 'pi', 'njGetMatrix': 'p', 'obj_model_draw': 'iip>i', 'model_draw': 'ii>i',
    'task_create': 'ppii>p', 'task_end': 'p', 'part_make': 'ppiii', 'hit_marker_make': 'ppppf', 'box_init': 'ppi',
    'stage_bar_set': 'p', 'kill_fx_b': 'ipppfi', 'snd_shot_play': 'pi>i', 'area_add': 'pp',
}
_CALLS = [0]


def _next():
    """which of the 25 calls this is"""
    _CALLS[0] += 1
    return _CALLS[0] % 25


def _piece(t, hp=1, culled=0, pos=(0.0, 0.0, 0.0), vel=(0.0, 0.0, 0.0), step=0, flag2=0, state=0):
    """a far piece's work (its 0x18-byte header before it): the fields set, the rest junk. Returns its address."""
    b = bytearray(t.rng.getrandbits(8) for _ in range(0x18 + 0xD4 + 0x20))
    o = 0x18
    struct.pack_into('<3f', b, o + 4, *pos)
    struct.pack_into('<3f', b, o + 0x10, *vel)
    struct.pack_into('<3i', b, o + 0x1C, t.rng.randint(-0x8000, 0x7FFF), t.rng.choice((0, 0x1000, -0x2000)),
                     t.rng.randint(-0x8000, 0x7FFF))
    struct.pack_into('<H', b, o + 0x30, hp)
    b[o + 0x2A] = flag2
    b[o] = culled
    b[o + 0x68] = state
    struct.pack_into('<f', b, o + 0x6C, t.rng.uniform(0, 40))
    struct.pack_into('<I', b, o + 0xCC, step)
    base = t.bytes(bytes(b))
    struct.pack_into('<I', t.mem, base - ARENA + o + 0xD0, base + o + 0xD4)
    return base + o


# -- boss2_far_draw -------------------------------------------------------------------------------------------
def boss2_far_draw(t):
    t.ret = None
    t.shallow = True
    dist = t.rng.randint(-500, 500)
    cam = t.bytes(bytes(0x20))
    t.poke32(cam + 8, dist & 0xFFFFFFFF)
    t.poke32(CAM, cam)
    return [_piece(t, flag2=t.rng.choice((0, 1, 2, 3)), pos=(t.rng.uniform(-30, 30), t.rng.uniform(-30, 30),
                                                        t.rng.uniform(-30, 30)))]


# -- boss2_far_update -----------------------------------------------------------------------------------------
def boss2_far_update(t):
    t.ret = None
    k = _next() - 1
    c = _Calls(t)
    c.replace(STAGE_BAR_SET, 'p')
    c.replace(KILL_FX_B, 'ipppfi')
    c.replace(SND_SHOT_PLAY, 'pi>i', ret=5)
    c.replace(TASK_END, 'p')
    c.replace(AREA_ADD, 'pp')
    step = (c.recorder('p', ret=1), c.recorder('p', ret=0), c.recorder('p', ret=0), c.recorder('p', ret=0))[k % 4]
    hp = 0 if k % 5 == 4 else t.rng.randint(1, 9)
    x = (3.0, -2.0, 10.0, -20.0)[k % 4]
    y = (10.0, 37.5, 37.4, 80.0)[k % 4]
    return [_piece(t, hp=hp, pos=(x, y, t.rng.uniform(-9, 9)), step=step)]


# -- boss2_far_make -------------------------------------------------------------------------------------------
def boss2_far_make(t):
    t.ret = 'r0'
    k = _next() - 1
    arm = t.buf(0x18 + 0xD4 + 0x40) + 0x18
    c = _Calls(t)
    c.replace(TASK_CREATE, 'ppii>p', ret=0 if k % 6 == 5 else arm)
    c.replace(PART_MAKE, 'ppiii')
    c.replace(HIT_MARKER_MAKE, 'ppppf')
    c.replace(BOX_INIT, 'ppi')
    spec = t.buf(0x40)
    return [spec, t.rng.choice((0, 0x44))]
