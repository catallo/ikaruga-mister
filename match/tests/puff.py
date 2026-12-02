"""tests for match/src/puff.c (tools/difftest.py; match/GUIDE.md says how they are written)"""
import struct

from common import ARENA
from model import _Calls

CAM = 0x8C1E7E90
TASK_CREATE = 0x8C079314
SIGS = {
    'njRotateZ': 'pi', 'njTranslate': 'pfff', 'njPushMatrixEx': '', 'njPopMatrixEx': '',
    'sprite_draw_here_nearer': 'fiipi', 'dust_puff_create': 'fffffffci', 'snd_midi_play': 'pi', 'task_end': 'p',
    'rand16': '>i', 'rand_f': '>f', 'dust_puff_update': 'p', 'dust_puff_draw': 'p', 'puff_seq_update': 'p',
}


def _puff(t, y=None, angle=None):
    """a puff's work (0x2C bytes) with its task header before it: returns the work"""
    b = bytearray(0x2C)
    struct.pack_into('<B', b, 0, t.u32(0, 255))
    struct.pack_into('<I', b, 4, t.u32(0x1020C, 0x1020F))
    struct.pack_into('<3f', b, 8, t.rng.uniform(-30, 30), y if y is not None else t.rng.uniform(-120, 120), 0.0)
    struct.pack_into('<f', b, 0x14, t.rng.uniform(-3, 0))
    struct.pack_into('<2f', b, 0x18, t.rng.uniform(0.1, 2), t.rng.uniform(0.1, 2))
    struct.pack_into('<f', b, 0x20, t.rng.uniform(-10, 10))
    struct.pack_into('<2i', b, 0x24, angle if angle is not None else t.u32(0, 0xFFFF), t.u32(-300, 300))
    return t.bytes(bytes(0x18) + bytes(b)) + 0x18


def dust_puff_draw(t):
    cam = bytearray(0x80)
    struct.pack_into('<i', cam, 0x18, t.u32(-100000, 100000))
    struct.pack_into('<i', cam, 8, t.u32(0, 3000))
    t.poke32(CAM, t.bytes(bytes(cam)))
    t.shallow = True
    t.ret = None
    return [_puff(t)]


def dust_puff_update(t):
    t.ret = None
    y = t.rng.choice((-100.0, -100.5, -99.5, 0.0, t.rng.uniform(-150, 100)))
    return [_puff(t, y=y)]


def dust_puff_create(t):
    t.ret = None
    c = _Calls(t)
    work = t.bytes(bytes(0x18 + 0x2C)) + 0x18
    c.replace(TASK_CREATE, 'ppii>p', ret=work if t.u32(0, 3) else 0, tag=1)
    return [t.f(-30, 30), t.f(-5, 5), t.f(-30, 30), t.f(-3, 1), t.f(-1, 1), t.f(-2, 3), t.f(0, 3),
            t.u32(0, 255), t.u32(-300, 300)]


def puff_seq_update(t):
    t.shallow = True
    t.ret = None
    state = t.rng.choice((0, 1, 2, 3, 3, 2, 7))
    timer = t.rng.choice((0, 1, 16, 31, 32, 33, 48, 64, 0x4B0, 0x4B1, 0x6A0, 0x6A1, 0x740, 0x741, t.u32(0, 0xFFFF)))
    return [t.bytes(struct.pack('<BBH', state, 0, timer)) + 0]


def puff_seq_start(t):
    t.ret = None
    c = _Calls(t)
    work = t.bytes(bytes(0x18 + 4)) + 0x18
    c.replace(TASK_CREATE, 'ppii>p', ret=work if t.u32(0, 3) else 0, tag=1)
    return []
