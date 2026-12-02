"""tests for match/src/sun.c (tools/difftest.py; match/GUIDE.md says how they are written)"""
import struct

from common import ARENA
from model import _Calls

CAM = 0x8C1E7E90
G_FRAME_RUN = 0x8C174E04
TASK_CREATE = 0x8C079314
SIGS = {
    'njRotateZ': 'pi', 'njRotateY': 'pi', 'njRotateX': 'pi', 'njTranslate': 'pfff', 'njPushMatrixEx': '',
    'njPopMatrixEx': '', 'njUnitMatrix': 'p', 'njCalcPointEx': 'pp', 'njSqrt': 'f>f',
    'sprite_draw_here_nearer': 'fiipi', 'sprite_draw_here_z': 'fiib8i', '__l_divs': 'ii>i', 'task_end': 'p',
    'light_fade_to': 'b52i', 'sun_init': 'p', 'sun_step': 'p', 'sun_update': 'p', 'sun_draw': 'p', 'sun_start': 'pp',
}


def _sun(t, strength=None, length=None, timer=None):
    """a sun's work (0x2C bytes) with its task header before it: returns the work"""
    b = bytearray(0x2C)
    struct.pack_into('<BBH', b, 0, 1, strength if strength is not None else t.u32(0, 255), timer or 0)
    struct.pack_into('<3f', b, 4, t.rng.uniform(-0.5, 0.5), t.rng.uniform(-0.5, 0.5), t.rng.uniform(0.5, 2.0))
    struct.pack_into('<f', b, 0x10, length if length is not None else t.rng.uniform(0.0, 1.2))
    struct.pack_into('<2i', b, 0x14, t.u32(0, 0xFFFF), t.u32(0, 0xFFFF))
    struct.pack_into('<3f', b, 0x1C, t.rng.uniform(-1, 1), t.rng.uniform(-1, 1), t.rng.uniform(-1, 1))
    return t.bytes(bytes(0x18) + bytes(b)) + 0x18


def sun_update(t):
    # the matrix routines are recorders (njCalcPointEx gives a place chosen here); njSqrt and the callback are run
    c = _Calls(t)
    c.replace(0x8C05A460, '')
    c.replace(0x8C05A2DC, '')
    c.replace(0x8C05AAD0, 'ii', tag=1)
    c.replace(0x8C05AA34, 'ii', tag=2)
    c.replace(0x8C05A9A0, 'ii', tag=3)
    words = [struct.unpack('<I', struct.pack('<f', t.rng.uniform(-2.0, 2.0)))[0] for _ in range(3)]
    c.replace(0x8C03C5E4, 'p-', tag=4, put=((1, words),))
    t.ret = None
    cb = c.recorder('p', tag=5)
    b = bytearray(0x2C)
    struct.pack_into('<I', b, 0x28, cb if t.u32(0, 2) else 0)
    struct.pack_into('<2i', b, 0x14, t.u32(0, 0xFFFF), t.u32(0, 0xFFFF))
    cam = bytearray(0x80)
    struct.pack_into('<4i', cam, 0x10, *(t.u32(0, 0xFFFF) for _ in range(4)))
    t.poke32(CAM, t.bytes(bytes(cam)))
    return [t.bytes(bytes(0x18) + bytes(b)) + 0x18]


def sun_draw(t):
    t.shallow = True
    t.ret = None
    t.poke32(G_FRAME_RUN, t.u32(0, 3))
    cam = bytearray(0x80)
    return [_sun(t, length=t.rng.choice((0.0, 0.3, 0.39, 0.4, 0.59, 0.6, 0.9, t.rng.uniform(0, 1.2))))]


def sun_init(t):
    t.ret = None
    return [_sun(t)]


def sun_step(t):
    t.ret = None
    timer = t.rng.choice((0, 174, 174, 174, 175, 176, 189, 189, 190, 191, 200, 299, 300, 301, t.u32(0, 400)))
    if timer in (174, 175, 176, 189, 190):
        strength = t.rng.choice((0, 1, 15, 16, 17, 17, 18, 32, 255))
    else:
        strength = t.rng.choice((0, 15, 16, 17, 32, 0xEE, 0xEF, 0xEF, 0xF0, 255, t.u32(0, 255)))
    return [_sun(t, strength=strength, timer=timer)]


def sun_start(t):
    t.ret = None
    c = _Calls(t)
    work = t.bytes(bytes(0x18 + 0x2C)) + 0x18
    c.replace(TASK_CREATE, 'ppii>p', ret=work if t.u32(0, 3) else 0, tag=1)
    init = c.recorder('p', tag=4) if t.u32(0, 1) else 0
    step = c.recorder('p', tag=5) if t.u32(0, 1) else 0
    return [init, step]


def sun_start_default(t):
    t.shallow = True
    t.ret = None
    return []


def light_sunset_fade(t):
    t.shallow = True
    t.ret = None
    return []
