"""tests for match/src/orbit_wave.c (tools/difftest.py; match/GUIDE.md says how they are written)"""
import struct

from common import ARENA
from model import _Calls

STAGE_POS = 0x8C1E7D64             # stage_pos (stage_state_q +0x40)
SHIPS = 0x8C1E7E88                 # DAT_8c1e7e88: the two ships' work
CAMERA = 0x8C1E7E90                # DAT_8c1e7e90: the stage camera's work (its dist at +8)
POD_SPAWN, AIM_PLAYER_INDEX, TASK_CREATE = 0x8C094DD4, 0x8C094524, 0x8C079314
STAGE_BAR_SET, KILL_FX, SND_SHOT_PLAY = 0x8C08FF98, 0x8C0904D0, 0x8C07E1B0
WISP_AIM_C, PIECE_SPAWN, OBJ_MAKE = 0x8C091780, 0x8C08C4F4, 0x8C08A3E8
OBJ_MODEL_DRAW, OBJ_MODEL_DRAW_NODES_MOTION, MODEL_DRAW = 0x8C0900F4, 0x8C090178, 0x8C07AB1C
HIT_LIST_ADD, POINT_TO_FIELD = 0x8C08A5E4, 0x8C079640
SEG_SHOT_A, SEG_SHOT_B = 0x8C098030, 0x8C0980E4

SIGS = {
    'task_end': 'p', 'njPushMatrixEx': '', 'njPopMatrixEx': '', 'njSetMatrix': 'pp', 'njGetMatrix': 'p',
    'njTranslateEx': 'p', 'njTranslate': 'pfff', 'njRotateX': 'pi', 'njRotateY': 'pi', 'njRotateZ': 'pi',
    'model_draw': 'ii>i', 'hit_list_add': 'ip', 'point_to_field': 'pp',
    'obj_model_draw': 'iip>i', 'obj_model_draw_nodes_motion': 'fiipppi>i',
}

_CALLS = [0]


def _next():
    """which of the 25 calls this is (so each case is run at least once)"""
    _CALLS[0] += 1
    return _CALLS[0] % 25


def _junk(t, n):
    return bytearray(t.rng.getrandbits(8) for _ in range(n))


def _f3(t):
    return t.rng.uniform(-30, 30), t.rng.uniform(-40, 40), t.rng.uniform(-3, 3)


def _wave(t, state, count, timer):
    """a wave's work (0x44 bytes) after its task header: its state, count and timer, its record's floats from random
    values, the rest junk"""
    rng = t.rng
    hdr = t.bytes(bytes(0x18))
    b = _junk(t, 0x44)
    struct.pack_into('<BBH', b, 0, state, count, timer)
    struct.pack_into('<3f', b, 4, *_f3(t))
    struct.pack_into('<f', b, 0x28, rng.choice((0.01, -0.01, rng.uniform(-1, 1))))
    t.bytes(bytes(b))
    return hdr + 0x18


def orbit_wave_update(t):
    t.ret = None
    k = _next()
    kind = k % 5
    stage = (1000.0, 1150.0, 1150.5, 1300.0)[(k // 5) % 4]
    t.pokef(STAGE_POS, stage)
    # pod_spawn is a recorder: it notes the record (16 words) and gives 0
    _Calls(t).replace(POD_SPAWN, 'p', ret=0, mem=((0, 16, 0, 4),))
    if kind == 0:
        state, count, timer = 0, 2, 20
    elif kind == 1:
        state, count, timer = 0, 0, 20
    elif kind == 2:
        state, count, timer = 0, t.rng.choice((0, 1, 3)), t.rng.choice((0, 19, 21, 255))
    elif kind == 3:
        state, count, timer = 1, t.rng.choice((0, 3)), t.rng.choice((0, 20))
    else:
        state, count, timer = 2, t.rng.choice((0, 3)), t.rng.choice((0, 20))
    return [_wave(t, state, count, timer)]


def orbit_wave_make(t):
    t.ret = None
    k = _next()
    idx = k % 2
    x = (5.0, -5.0, 0.0, -0.0, 0.5)[(k // 2) % 5]
    ships = [t.buf(0x80), t.buf(0x80)]
    for i, s in enumerate(ships):
        t.pokef(s + 0x60, x if i == idx else -x)
        t.pokef(s + 0x64, t.rng.uniform(-40, 40))
        t.pokef(s + 0x68, t.rng.uniform(-3, 3))
    t.poke32(SHIPS, ships[0])
    t.poke32(SHIPS + 4, ships[1])
    # the aim is a recorder giving the ship's index
    _Calls(t).replace(AIM_PLAYER_INDEX, 'p', ret=idx)
    # task_create is a recorder: it notes the routine's arguments and gives the work (or 0 when no task is made)
    w = t.buf(0x44) if k % 7 else 0
    _Calls(t).replace(TASK_CREATE, 'ppii', ret=w)
    return [t.floats(3, -30, 30)]


# ---- the serpent segments ----

def _serp(t, dying=0, state=0, count=8, team=0x36, mode=0, arrived=0, hit=0, frame=0.0):
    """a serpent's work (0xE4 bytes, the task header before it): its header's dying byte, its state, count, hit,
    arrived, mode, team and hit points, its place and angles, its frame and its nodes (a junk pointer)"""
    hdr = bytearray(0x18)
    hdr[1] = dying
    b = _junk(t, 0xE4)
    b[0], b[1], b[2], b[4], b[7] = hit, count, state, arrived, mode
    struct.pack_into('<3f', b, 0xC, *_f3(t))
    struct.pack_into('<3f', b, 0x18, *_f3(t))
    struct.pack_into('<3i', b, 0x24, t.rng.getrandbits(16), t.rng.getrandbits(16), t.rng.getrandbits(16))
    struct.pack_into('<f', b, 0x30, frame)
    b[0x36] = team
    struct.pack_into('<H', b, 0x3C, t.rng.choice((0, 1, 120)))
    struct.pack_into('<I', b, 0xA0, t.buf(0x20))
    return t.bytes(bytes(hdr) + bytes(b)) + 0x18


def _seg(t, serp, hp=5, team=0x36, fn=0, shots=0, pos=None):
    """a segment's work (0x70 bytes) after its task header: its hit object (team, hp), its place, its shots, its
    serpent, its row place and its shot routine"""
    hdr = t.bytes(bytes(0x18))
    b = _junk(t, 0x70)
    b[2] = team
    struct.pack_into('<H', b, 8, hp)
    struct.pack_into('<2f', b, 0x40, *(pos if pos is not None else (t.rng.uniform(-30, 30), t.rng.uniform(-40, 40))))
    b[0x58] = shots
    struct.pack_into('<I', b, 0x5C, serp)
    struct.pack_into('<3f', b, 0x60, *_f3(t))
    struct.pack_into('<I', b, 0x6C, fn)
    t.bytes(bytes(b))
    return hdr + 0x18


def _camera(t):
    """the stage camera's work, with its dist (+8) a little off zero"""
    cam = t.buf(0x40)
    t.poke32(CAMERA, cam)
    t.poke32(cam + 8, t.rng.choice((0, 100, 0xFFFFFF9C, t.rng.randint(0, 200))))


def serpent_seg_update(t):
    t.ret = None
    k = _next()
    dying = 1 if k % 6 == 0 else 0
    hp = 0 if k % 3 == 0 else 5
    serp = _serp(t, dying=dying, state=t.rng.choice((0, 2, 3, 4)), count=t.rng.choice((1, 2, 8, 12)))
    _Calls(t).replace(STAGE_BAR_SET, 'p', ret=0)
    _Calls(t).replace(KILL_FX, 'ip-ifi', ret=0, mem=((2, 3, 0, 4),))
    _Calls(t).replace(SND_SHOT_PLAY, 'pi', ret=0)
    fn = _Calls(t).recorder('p', ret=0) if k % 2 else 0
    return [_seg(t, serp, hp=hp, team=t.rng.choice((0x35, 0x36)), fn=fn)]


def serpent_seg_draw(t):
    t.ret = None
    t.shallow = True
    k = _next()
    _camera(t)
    serp = _serp(t, arrived=(k // 2) % 2, mode=k % 2)
    # obj_model_draw gives the drawn flag: 0 (not drawn) on some calls, else 1
    _Calls(t).replace(OBJ_MODEL_DRAW, 'iip', ret=0 if k % 4 else 1)
    return [_seg(t, serp, hp=5, pos=(t.rng.uniform(-30, 30), t.rng.uniform(-40, 40)))]


def serpent_seg_make(t):
    t.ret = None
    k = _next()
    serp = _serp(t, team=(0x36, 0x37)[k % 2])
    seg = t.buf(0x70) if k % 7 else 0
    _Calls(t).replace(TASK_CREATE, 'ppii', ret=seg)
    _Calls(t).replace(OBJ_MAKE, 'ppiiipp')
    fn = (SEG_SHOT_A, SEG_SHOT_B, 0)[k % 3]
    return [serp, 0, t.floats(3, -30, 30), t.u32(0, 0xFFFF), fn]


def _shot(t, k):
    serp = _serp(t, state=(0, 2, 3, 4)[k % 4])
    shots = (0, 1, 15, 16, 0xF0, 0xFF)[k % 6]
    return [_seg(t, serp, hp=5, team=(0x36, 0x37)[(k // 4) % 2], shots=shots)]


def serpent_seg_shot_a(t):
    t.ret = None
    k = _next()
    _Calls(t).replace(WISP_AIM_C, 'fi-i', ret=0, mem=((1, 3, 0, 4),))
    _Calls(t).replace(PIECE_SPAWN, 'ippff', ret=0)
    return _shot(t, k)


def serpent_seg_shot_b(t):
    t.ret = None
    k = _next()
    _Calls(t).replace(WISP_AIM_C, 'fi-i', ret=0, mem=((1, 3, 0, 4),))
    _Calls(t).replace(PIECE_SPAWN, 'ippff', ret=0)
    return _shot(t, k)


def serpent_draw(t):
    t.ret = None
    t.shallow = True
    k = _next()
    _camera(t)
    serp = _serp(t, arrived=(k // 2) % 2, mode=k % 2, team=(0x36, 0x35)[(k // 4) % 2])
    # obj_model_draw_nodes_motion gives the serpent's hit flag: 0 (not hit) on some calls, else 1
    _Calls(t).replace(OBJ_MODEL_DRAW_NODES_MOTION, 'fiipppi', ret=0 if k % 3 else 1)
    return [serp]
