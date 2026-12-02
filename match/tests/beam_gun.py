"""tests for match/src/beam_gun.c (tools/difftest.py; match/GUIDE.md says how they are written). A beam gun's work is
built here (its header, its fields). The matrix calls and the sounds are shallow (noted, not run); the beam (lbeam_make),
the model draw and the task are recorders; the matrix's point is a recorder that writes the value the game's would."""
import struct

from model import _Calls

CAM = 0x8C1E7E90
DRIFT = 0x8C200DF4
LBEAM = 0x8C0939E4
OBJ_MODEL_DRAW = 0x8C0900F4
NJ_CALC_POINT = 0x8C03C5E4       # njCalcPointEx
SIGS = {
    'njTranslate': 'ifff', 'njTranslateEx': 'p', 'njRotateX': 'pi', 'njRotateY': 'pi', 'njRotateZ': 'pi',
    'njUnitMatrix': 'p', 'hit_list_add': 'ip', 'snd_midi_play': 'pi>i', 'task_end': 'p',
    'obj_model_draw': 'iip>i', 'lbeam_make': 'fiiiiiii',
}
# (state, y, stop, timer, snd, model): each call of beam_gun_update by its number mod 8
BEAM_CASES = [
    (0, -20.0, 0.0, 0, 0, 1),                      # below its stop: state 1
    (0, -20.0, -50.0, 0, 0, 1),                    # above its stop: nothing
    (1, -20.0, 0.0, 0, 0, 1),                      # fires the beam, no sound after it
    (1, -20.0, 0.0, 16, 0, 1),                     # fires the beam, the sound counts down after it
    (2, -20.0, 0.0, 0, 1, 1),                      # the sound's count reaches 0: it plays; below 0 and drawn: ends
    (2, 20.0, 0.0, 0, 5, 1),                       # counting down; above 0
    (2, -20.0, 0.0, 0, 0, 0),                      # below 0 but not drawn: stays
    (3, -20.0, 0.0, 0, 0, 1),                      # a state past 2: nothing
]
_CALLS = [0]


def _next():
    """which of the 25 calls this is"""
    _CALLS[0] += 1
    return _CALLS[0] % 25


def _f(x):
    """a float as the 32-bit word the game holds"""
    return struct.unpack('<I', struct.pack('<f', x))[0]


def _beam(t, state, y, stop, timer, snd, model, team):
    """a beam gun's work (0x7C bytes, its task header before it) with its fields as the routines read them"""
    addr = t.bytes(bytes(0x18))
    b = bytearray(t.rng.getrandbits(8) for _ in range(0x7C))
    struct.pack_into('<B', b, 0x00, model)
    struct.pack_into('<3f', b, 0x04, t.rng.uniform(-30, 30), y, t.rng.uniform(-30, 30))
    struct.pack_into('<i', b, 0x20, t.rng.randint(-0x8000, 0x7FFF))
    struct.pack_into('<B', b, 0x2A, team)
    struct.pack_into('<B', b, 0x68, state)
    struct.pack_into('<B', b, 0x6A, timer)
    struct.pack_into('<B', b, 0x6B, snd)
    struct.pack_into('<3f', b, 0x6C, *(t.rng.uniform(-30, 30) for _ in range(3)))
    struct.pack_into('<f', b, 0x78, stop)
    t.bytes(bytes(b))
    return addr + 0x18


def beam_gun_update(t):
    t.ret = None
    t.shallow = True
    k = _next() - 1
    state, y, stop, timer, snd, model = BEAM_CASES[k % 8]
    t.pokef(DRIFT, t.rng.uniform(0.5, 3.0))                  # the stage's drift a frame (8C200DF4)
    c = _Calls(t)
    c.replace(LBEAM, 'fiiiiiii', ret=0)                            # the beam (its own test is lbeam's)
    c.replace(NJ_CALC_POINT, 'pp', put=((1, [_f(t.rng.uniform(-30, 30)) for _ in range(3)]),))
    w = _beam(t, state, y, stop, timer, snd, model, (k * 37) % 256)
    return [w]


def beam_gun_draw(t):
    t.ret = None
    t.shallow = True
    k = _next() - 1
    c = _Calls(t)
    c.replace(OBJ_MODEL_DRAW, 'iip', ret=k % 2)                    # the draw comes out (1) or not (0)
    cam = t.bytes(bytes(0x20))
    t.poke32(cam + 8, t.rng.randint(-500, 500) & 0xFFFFFFFF)
    t.poke32(CAM, cam)
    return [_beam(t, 0, t.rng.uniform(-30, 30), 0.0, 0, 0, 0, 0)]
