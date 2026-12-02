"""tests for match/src/boss_side.c (tools/difftest.py; match/GUIDE.md says how they are written). The routines run
deep; the matrix calls, the light, the model, the hit lists and the sprite are recorders (_Calls) that note their
arguments, and the maker's task_create, model_nodes_open, aim_angle and obj_make give back what the test chooses
(a work, the node tree, the hit objects' words). calc_point_rot is a recorder that gives back the point the draw
then uses. rand_f runs (it is the game's own)."""
import struct

from model import _Calls
from common import ARENA

CAM = 0x8C1E7E90
TASK_CREATE = 0x8C079314
CALC_POINT_ROT = 0x8C079694
MODEL_NODES_OPEN = 0x8C07AC60
AIM_ANGLE = 0x8C094550
OBJ_MAKE = 0x8C08A3E8
OBJ_MODEL_DRAW = 0x8C0900F4
NJ_PUSH, NJ_POP = 0x8C05A460, 0x8C05A2DC
NJ_TRANSLATE, NJ_ROTX, NJ_ROTY = 0x8C05D18C, 0x8C05A9A0, 0x8C05AA34
LIGHT_POINT = 0x8C07D194
MODEL_DRAW_NODES_MOTION = 0x8C07AE70
HIT_LIST_ADD = 0x8C08A5E4
SPRITE_DRAW_HERE_Z = 0x8C07B2C8
_CALLS = [0]


def _next():
    """which of the 25 calls this is (0 to 24)"""
    _CALLS[0] += 1
    return (_CALLS[0] - 1) % 25


def _f(v):
    return struct.unpack('<I', struct.pack('<f', v))[0]


def _camera(t):
    """the stage camera's work: its distance (+8) is the one the draws take off the places"""
    cam = t.bytes(bytes(0x20))
    t.poke32(cam + 8, t.rng.randint(-500, 500) & 0xFFFFFFFF)
    t.poke32(CAM, cam)


def _work(t, size, fill):
    """a task's work with its 0x18-byte header before it (junk, then fill(bytearray, offset of the work))"""
    b = bytearray(t.rng.getrandbits(8) for _ in range(0x18 + size))
    fill(b, 0x18)
    return t.bytes(bytes(b)) + 0x18


def _matrix(c):
    """the matrix calls of a draw: noted, and given nothing back"""
    c.replace(NJ_PUSH, '', 0, 1)
    c.replace(NJ_POP, '', 0, 2)
    c.replace(NJ_TRANSLATE, 'ifff', 0, 3)
    c.replace(NJ_ROTX, 'pi', 0, 4)
    c.replace(NJ_ROTY, 'pi', 0, 5)


# -- boss_side_draw -------------------------------------------------------------------------------------------
def boss_side_draw(t):
    t.ret = None
    k = _next()
    _camera(t)
    c = _Calls(t)
    _matrix(c)
    words = [_f(t.rng.uniform(-40, 40)) for _ in range(3)]
    c.replace(CALC_POINT_ROT, '--', 0, 6, mem=[(0, 3, 0, 4)], put=[(1, words)])     # the point out (pd)
    c.replace(LIGHT_POINT, 'i-pff', 0, 7, mem=[(1, 3, 0, 4)])                       # the light's point, noted
    c.replace(MODEL_DRAW_NODES_MOTION, 'fiippi', 0, 8)
    c.replace(HIT_LIST_ADD, 'ip', 0, 9)
    nodes = t.buf(0x14 * 6)
    combo = k % 4                                                                   # the two hit objects in use or not
    b1, b2 = combo & 1, combo >> 1
    skip_light = k % 7 == 6                                                         # the first hit object marked
    state = (2, 3)[k % 2] if k % 5 == 4 else (k // 5) % 2
    kind = t.rng.getrandbits(16) | 2 if skip_light else t.rng.getrandbits(16) & ~2

    def fill(b, o):
        b[o + 8] = state
        struct.pack_into('<H', b, o + 0x7C, kind)
        b[o + 0x7F] = t.rng.randint(1, 15) if b1 else t.rng.choice((0, 0x10, 0x30))
        b[o + 0xBF] = t.rng.randint(1, 15) if b2 else t.rng.choice((0, 0x20, 0x50))
        struct.pack_into('<3f', b, o + 0x40, *[t.rng.uniform(-200, 200) for _ in range(3)])
        struct.pack_into('<f', b, o + 0x5C, t.rng.uniform(0, 60))
        b[o + 0x5A] = t.rng.randint(0, 3)
        struct.pack_into('<i', b, o + 0x6C, t.rng.choice((0x4000, 0x2000, -0x3000)))
        for at in (0xAC, 0xB0, 0xEC, 0xF0):
            struct.pack_into('<f', b, o + at, t.rng.uniform(-30, 30))
        struct.pack_into('<I', b, o + 0x78, nodes)

    return [_work(t, 0xFC, fill)]


# -- boss_side_make -------------------------------------------------------------------------------------------
def boss_side_make(t):
    t.ret = None
    k = _next()
    arm = _work(t, 0xFC, lambda b, o: None)
    nodes = t.buf(0x14 * 6)
    c = _Calls(t)
    c.replace(TASK_CREATE, 'ppii>p', 0 if k % 6 == 5 else arm, 1)          # no room on k % 6 == 5
    c.replace(MODEL_NODES_OPEN, 'i', nodes, 2)
    c.replace(AIM_ANGLE, 'ip', t.rng.randint(0, 0xFFFF), 3)
    hit = [t.rng.getrandbits(32) for _ in range(16)]                               # what obj_make leaves in a hit object
    c.replace(OBJ_MAKE, 'ppiiipp', 0, 4, put=[(1, hit)])
    return []


# -- boss_part_draw -------------------------------------------------------------------------------------------
def boss_part_draw(t):
    t.ret = None
    k = _next()
    _camera(t)
    c = _Calls(t)
    _matrix(c)
    c.replace(OBJ_MODEL_DRAW, 'iiip', 1 if k % 4 == 0 else 0, 6)          # culled or drawn
    c.replace(HIT_LIST_ADD, 'ip', 0, 7)
    c.replace(SPRITE_DRAW_HERE_Z, 'fii-i', 0, 8, mem=[(2, 2, 0, 4)])             # the flash: its scale noted
    flash = 0 if k % 3 == 0 else 1
    parent = t.buf(0xFC)
    t.poke8(parent + 0x11, flash)

    def fill(b, o):
        struct.pack_into('<3f', b, o + 4, *[t.rng.uniform(-200, 200) for _ in range(3)])
        struct.pack_into('<i', b, o + 0x20, t.rng.randint(-0x8000, 0x7FFF))
        b[o + 0x2A] = (k // 2) % 2 | (t.rng.getrandbits(8) & 0xFE)                # the team's bit 0 picks 7 or 4
        struct.pack_into('<H', b, o + 0x6C, t.rng.getrandbits(16))
        struct.pack_into('<I', b, o + 0x78, t.rng.getrandbits(32))
        struct.pack_into('<I', b, o + 0x7C, parent)

    return [_work(t, 0x80, fill)]
