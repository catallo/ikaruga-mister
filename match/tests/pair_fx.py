"""tests for match/src/pair_fx.c (tools/difftest.py; match/GUIDE.md says how they are written)"""
import struct

from common import ARENA
from model import _Calls

STAGE_POS = 0x8C1E7D64             # stage_state_q +0x40
TASK_CREATE = 0x8C079314
CAM = 0x8C1E7E90                  # the camera's work (dist at +8)

SIGS = {
    'task_create': 'ppii>p', 'task_end': 'p', 'FUN_8c09915c': '', 'FUN_8c09744c': 'b64>p', 'model_draw': 'ii>i',
    'pair_update': 'p', 'njPushMatrixEx': '', 'njPopMatrixEx': '', 'njTranslate': 'pfff', 'njRotateX': 'pi',
    'njRotateY': 'pi', 'njRotateZ': 'pi', 'obj_model_draw_nodes_motion': 'fiipppi>i', 'node_flash': 'i',
    'hit_list_add': 'ip', 'sprite_draw_here_nearer': 'fiib8i',
}


def pair_update(t):
    t.shallow = True
    t.ret = None
    t.pokef(STAGE_POS, t.rng.choice((2000.0, 2100.0, 2100.5, 2101.0, 0.0, 1500.0, 3000.0)))
    w = t.bytes(bytes(0x18) + bytes([t.u32(0, 1), 0]) + bytes(14)) + 0x18
    return [w]


def pair_create(t):
    t.shallow = True
    t.ret = None
    if t.u32(0, 3) == 0:
        c = _Calls(t)
        c.replace(TASK_CREATE, 'ppii', ret=0, tag=1)
    return []


def pair_model_a(t):
    t.shallow = True
    t.ret = 'r0'
    obj = t.buf(0x100)
    t.mem[obj - ARENA + 0xB8] = t.u32(0, 1)
    return [obj]


def pair_model_b(t):
    t.shallow = True
    t.ret = 'r0'
    obj = t.buf(0x100)
    t.mem[obj - ARENA + 0xB8] = t.u32(0, 1)
    return [obj]


def pair_draw(t):
    t.shallow = True
    t.ret = None
    cam = t.bytes(bytes(0x20))
    t.poke32(cam + 8, t.rng.randint(-500, 500) & 0xFFFFFFFF)
    t.poke32(CAM, cam)
    w = t.buf(0x1C8)
    o = w - ARENA
    f = t.rng.uniform
    struct.pack_into('<3f', t.mem, o + 4, f(-30, 30), f(-40, 40), f(-3, 3))
    struct.pack_into('<ii', t.mem, o + 0x20, t.rng.randint(-0x8000, 0x8000), t.rng.randint(-0x8000, 0x8000))
    t.mem[o + 0x2A] = t.u32(0, 255)
    struct.pack_into('<f', t.mem, o + 0xC4, f(0, 5))
    struct.pack_into('<12f', t.mem, o + 0xC8, *(f(-30, 30) for _ in range(12)))
    struct.pack_into('<f', t.mem, o + 0x1B0, t.rng.choice((0.0, -1.0, 0.5, 5.0, 12.0)))
    struct.pack_into('<i', t.mem, o + 0x1B4, t.rng.randint(0, 0xFFFF))
    struct.pack_into('<I', t.mem, o + 0x1C4, t.buf(0x90))
    return [w]


UNREACHED = {}
