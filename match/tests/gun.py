"""tests for match/src/gun.c (tools/difftest.py; match/GUIDE.md says how they are written). A gun's work is built here
(its header, its fields). The matrix calls, the sparks and debris and the sounds are shallow (noted, not run). The
model draw, the area probe and the task are recorders that choose their results; the matrix's point and the polar
point are recorders that write the values the game's routines would."""
import struct

from model import _Calls

CAM = 0x8C1E7E90
DRIFT = 0x8C200DF4
STAGE_FLAGS = 0x8C1E7D50         # stage_state_q +0x2C: the bit 4 ends a gun's firing (its flag byte)
SPEC_SETTING = 0x8C174E18        # the setting a gun made from a spec with its flag set needs (on: 1)
TASK_CREATE = 0x8C079314
OBJ_MODEL_DRAW = 0x8C0900F4
AREA_PROBE = 0x8C08B1E4
NJ_CALC_POINT = 0x8C03C5E4       # njCalcPointEx
POLAR_POINT = 0x8C0796E0
SIGS = {
    'njTranslate': 'ifff', 'njTranslateEx': 'p', 'njRotateX': 'pi', 'njRotateY': 'pi', 'njUnitMatrix': 'p',
    'polar_point': 'fi-', 'kill_fx': 'ippiif', 'kill_burst': 'ippif', 'snd_shot_play': 'pi>i',
    'debris_create': 'ipb12>p', 'piece_spawn': 'cppff', 'hit_list_add': 'ip', 'part_make': 'ppiii',
    'task_end': 'p', 'snd_midi_play': 'pi>i', 'obj_model_draw': 'iip>i', 'area_probe': 'p>i',
}
_CALLS = [0]


def _next():
    """which of the 25 calls this is"""
    _CALLS[0] += 1
    return _CALLS[0] % 25


def _f(x):
    """a float as the 32-bit word the game holds"""
    return struct.unpack('<I', struct.pack('<f', x))[0]


def _gun(t, model, y, hp, state, timer, team):
    """a gun's work (0x84 bytes, its task header before it) with its fields set as the routines read them: its
    model, its place, its angle, its hit object's team and hit points, its state and timer; returns its address"""
    addr = t.bytes(bytes(0x18))
    b = bytearray(t.rng.getrandbits(8) for _ in range(0x84))
    struct.pack_into('<B', b, 0x00, model)
    struct.pack_into('<3f', b, 0x04, t.rng.uniform(-30, 30), y, t.rng.uniform(-30, 30))
    struct.pack_into('<i', b, 0x20, t.rng.randint(-0x8000, 0x7FFF))
    struct.pack_into('<B', b, 0x2A, team)
    struct.pack_into('<H', b, 0x30, hp)
    struct.pack_into('<B', b, 0x68, state)
    struct.pack_into('<B', b, 0x6A, timer)
    struct.pack_into('<3f', b, 0x6C, *(t.rng.uniform(-30, 30) for _ in range(3)))
    struct.pack_into('<3f', b, 0x78, *(t.rng.uniform(-30, 30) for _ in range(3)))
    t.bytes(bytes(b))
    return addr + 0x18


# (y, model, hp, the hit point's area probe, stage flag 4 (ends the firing), state, timer) for each call of
# gun_update, by the call's number mod 8: each path of the routine once (and the timer at 16, a round fires)
GUN_CASES = [
    (-20.0, 1, 5, 0, 0, 1, 16),                    # fires a round
    (-20.0, 1, 5, 0, 0, 1, 5),                     # firing, no round this frame
    (-20.0, 1, 5, 0, 0, 0, 0),                     # not firing yet
    (-20.0, 1, 5, 0, 4, 1, 0),                     # the stage's flag stops it
    (-20.0, 1, 5, 1, 0, 1, 0),                     # its hit point in an area: bursts
    (-20.0, 1, 0, 0, 0, 1, 0),                     # shot down: kill_fx
    (-50.0, 1, 5, 0, 0, 1, 0),                     # past -40 and drawn: ends
    (-50.0, 0, 5, 0, 0, 1, 16),                    # past -40 but not drawn: stays, fires
]


def gun_update(t):
    t.ret = None
    t.shallow = True
    k = _next() - 1
    y, model, hp, probe, flag, state, timer = GUN_CASES[k % 8]
    c = _Calls(t)
    c.replace(AREA_PROBE, 'p>i', ret=probe)
    c.replace(NJ_CALC_POINT, 'pp', put=((1, [_f(t.rng.uniform(-30, 30)) for _ in range(3)]),))
    c.replace(POLAR_POINT, 'fi-', put=((1, [_f(t.rng.uniform(-3, 3)) for _ in range(3)]),))
    t.pokef(DRIFT, t.rng.uniform(0.5, 3.0))                  # the stage's drift a frame (8C200DF4)
    t.poke8(STAGE_FLAGS, flag)
    w = _gun(t, model, y + t.rng.uniform(-1, 1), hp, state, timer, (k * 37) % 256)
    return [w]


def gun_draw(t):
    t.ret = None
    t.shallow = True
    k = _next() - 1
    c = _Calls(t)
    c.replace(OBJ_MODEL_DRAW, 'iip', ret=k % 2)                    # the draw comes out (1) or not (0)
    cam = t.bytes(bytes(0x20))
    t.poke32(cam + 8, t.rng.randint(-500, 500) & 0xFFFFFFFF)
    t.poke32(CAM, cam)
    return [_gun(t, 0, t.rng.uniform(-30, 30), 5, 0, 0, 0)]


def gun_make(t):
    t.ret = None
    t.shallow = True
    k = _next() - 1
    work = t.buf(0x84 + 0x18) + 0x18
    c = _Calls(t)
    c.replace(TASK_CREATE, 'ppii>p', ret=0 if k % 6 == 5 else work)
    t.pokef(DRIFT, t.rng.uniform(0.5, 3.0))                  # the stage's drift a frame (8C200DF4)
    t.poke8(SPEC_SETTING, k % 2)                                   # the setting: a gun made when it is on
    spec = bytearray(0x40)
    spec[0x3F] = 0 if k % 3 == 0 else 1
    return [t.bytes(bytes(spec))]
