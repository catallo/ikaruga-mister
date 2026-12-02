"""tests for match/src/tumbler.c (tools/difftest.py; match/GUIDE.md says how they are written)"""
import struct

from common import ARENA
from model import _Calls

STAGE_FLAGS = 0x8C1E7D50            # stage_state_q +0x2C
CAM = 0x8C1E7E90                    # DAT_8c1e7e90: the camera's work (dist at +8)
SIGS = {
    'task_create': 'ppii>p', 'task_end': 'p', 'rand16': '>i', 'njSin': 'i>f', 'njPushMatrixEx': '',
    'njPopMatrixEx': '', 'njTranslate': 'pfff', 'sprite_draw_here_nearer': 'fiib8i', 'draw_blend': 'i',
    'njRotateX': 'pi', 'njRotateY': 'pi', 'njRotateZ': 'pi', 'obj_model_draw': 'iip',
    'explode_at': 'p', 'debris_create_at': 'fipi', 'obj_make': 'ppchhpp', 'obj_init': 'pchhpp',
}


def _tumbler(t, hp=20, team=0x35, life=None, angle=None, scale=None, fades=None, step=None):
    """a tumbler's work (0x94 bytes) with its task header (0x18) before it; returns the work's address"""
    b = bytearray(0x94)
    struct.pack_into('<H', b, 0, life if life is not None else t.u32(0, 120))
    struct.pack_into('<3f', b, 4, *[t.rng.uniform(-30, 30), t.rng.uniform(-40, 40), t.rng.uniform(-2, 2)])
    struct.pack_into('<3i', b, 0x10, *[t.rng.getrandbits(16) for _ in range(3)])
    struct.pack_into('<BBH', b, 0x1E, team, 0, 0)
    struct.pack_into('<H', b, 0x24, hp)
    struct.pack_into('<3f', b, 0x5C, *[t.rng.uniform(-30, 30), t.rng.uniform(-40, 40), t.rng.uniform(-2, 2)])
    struct.pack_into('<3f', b, 0x68, *[t.rng.uniform(-30, 30), t.rng.uniform(-40, 40), t.rng.uniform(-2, 2)])
    struct.pack_into('<i', b, 0x74, angle if angle is not None else t.rng.choice((0, 0x2000, 0x3FF0, 0x4000,
                                                                              t.u32(0, 0x4000))))
    struct.pack_into('<i', b, 0x78, step if step is not None else t.rng.choice((0x100, 0x200, 0x3000, 0x80)))
    fa, fb = fades if fades is not None else (t.u32(0, 255), t.u32(0, 255))
    struct.pack_into('<BB', b, 0x7C, fa, fb)
    struct.pack_into('<f', b, 0x80, t.rng.uniform(0.0, 1.5))
    struct.pack_into('<i', b, 0x84, t.rng.getrandbits(16))
    struct.pack_into('<f', b, 0x88, t.rng.uniform(0.0, 2.0))
    sc = scale if scale is not None else t.rng.uniform(0.0, 1.4)
    struct.pack_into('<2f', b, 0x8C, sc, sc)
    return t.bytes(bytes(0x18) + bytes(b)) + 0x18


CASES = [0]                         # the calls so far: each run's 25 calls cycle through the cases


def tumbler_update(t):
    t.ret = None
    t.shallow = True                # explode_at and debris_create_at make the hardware's effects: noted, not run
    t.poke8(STAGE_FLAGS, t.rng.choice((0, 0, 0, 2, 1)))
    k = CASES[0] % 10               # every case in any 10 calls in a row
    CASES[0] += 1
    if k == 0:
        return [_tumbler(t, hp=0)]                                       # no hit points: blows up
    if k == 1:
        t.poke8(STAGE_FLAGS, 2)                                          # the stage's flag: blows up
        return [_tumbler(t)]
    if k == 2:
        return [_tumbler(t, life=1, angle=t.rng.choice((0x3F00, 0x3FFF)), fades=(0, 0), scale=1.3)]    # its life ends: 20 pieces
    if k == 3:
        return [_tumbler(t, life=0, angle=0x4000)]                       # the life is 0 already (wraps to 0xFFFF)
    if k == 4:
        return [_tumbler(t, life=t.u32(0, 60), angle=0x4000, scale=t.rng.choice((1.25, 1.2, 1.3)))]
    if k == 5:
        return [_tumbler(t, life=1, team=0x36, angle=0x4000)]          # even team: the debris flags 0x22
    if k == 6:
        return [_tumbler(t, life=0x1D, angle=0x7FFF)]
    return [_tumbler(t, life=t.u32(0, 120), team=t.rng.choice((0x35, 0x36)))]


def tumbler_draw(t):
    cam = t.bytes(bytes(0x20))
    t.poke32(cam + 8, t.rng.randint(-500, 500) & 0xFFFFFFFF)
    t.poke32(CAM, cam)
    t.shallow = True
    t.ret = None
    fades = t.rng.choice(((0, 0), (0, 5), (7, 0), (9, 9), (255, 1)))
    return [_tumbler(t, team=t.rng.choice((0x35, 0x36)), fades=fades)]


def tumbler_create(t):
    _Calls(t)
    t.shallow = True
    t.ret = None
    frm = t.floats(3, -30.0, 30.0)
    to = t.floats(3, -30.0, 30.0)
    return [frm, to, t.rng.choice((0x80, 0x100, t.u32(0, 0x3FFF))), t.u32(0, 1), t.u32(0, 255)]
