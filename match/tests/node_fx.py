"""tests for match/src/node_fx.c (tools/difftest.py; match/GUIDE.md says how they are written)"""
import struct

from common import ARENA
from model import _Calls

G_FRAME_RUN = 0x8C174E04
STAGE_SPEED = 0x8C1E7D68          # stage_state_q +0x44
TASK_CREATE = 0x8C079314

SIGS = {
    'task_create': 'ppii>p', 'task_end': 'p', 'rand_f': '>f', 'njPushMatrixEx': '', 'njPopMatrixEx': '',
    'njTranslateEx': 'p', 'njTranslate': 'pfff', 'njRotateY': 'pi', 'sprite_draw_3d': 'iib8i>i',
    'node_flash': 'i', 'node_model_draw': 'p>i', 'model_draw': 'ii>i', 'model_nodes_open': 'i>p',
    'model_nodes_close': 'p', 'model_draw_nodes_motion': 'fiippi>i', 'motion_step': 'iiipf>i',
    'node_fx_end': 'p',
}


def _node_fx(t, kind=None, done=None, speed_zero=None):
    """a flash task's work (0x18 bytes) with its task header (0x18) before it. Returns the work's address"""
    b = bytearray(0x18)
    b[0] = done if done is not None else t.u32(0, 1)
    b[1] = kind if kind is not None else t.u32(0, 1)
    struct.pack_into('<3f', b, 4, t.rng.uniform(-30, 30), t.rng.uniform(-40, 40), t.rng.uniform(-3, 3))
    struct.pack_into('<f', b, 0x10, t.rng.uniform(0.0, 5.0))
    struct.pack_into('<I', b, 0x14, t.buf(0x90))
    return t.bytes(bytes(0x18) + bytes(b)) + 0x18


def _speed(t, zero=None):
    t.pokef(STAGE_SPEED, 0.0 if (zero if zero is not None else t.u32(0, 1)) else t.rng.uniform(0.5, 3.0))


def node_flash(t):
    t.shallow = True
    t.ret = None
    t.poke32(G_FRAME_RUN, t.u32(0, 255))
    return [t.u32(0, 3)]


def node_model_draw(t):
    t.shallow = True
    t.ret = 'r0'
    return [_node_fx(t)]


def node_fx_draw(t):
    t.shallow = True
    t.ret = None
    t.poke32(G_FRAME_RUN, t.u32(0, 255))
    return [_node_fx(t)]


def node_fx_update(t):
    t.shallow = True
    t.ret = None
    _speed(t)
    return [_node_fx(t, done=t.u32(0, 1))]


def node_fx_end(t):
    t.shallow = True
    t.ret = None
    return [_node_fx(t)]


def node_fx_create(t):
    t.shallow = True
    t.ret = 'r0'
    src = t.buf(0x40)                                     # the source object: its place, and its kind byte at +0x38
    struct.pack_into('<3f', t.mem, src - ARENA, t.rng.uniform(-30, 30), t.rng.uniform(-40, 40), t.rng.uniform(-3, 3))
    t.mem[src - ARENA + 0x38] = t.u32(0, 255)
    if t.u32(0, 3) == 0:
        c = _Calls(t)
        c.replace(TASK_CREATE, 'ppii', ret=0, tag=1)
    return [src]


UNREACHED = {}
