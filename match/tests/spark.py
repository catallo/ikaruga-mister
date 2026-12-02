"""tests for match/src/spark.c (tools/difftest.py; match/GUIDE.md says how they are written)"""
import struct

from common import ARENA
from model import _Calls

CAM = 0x8C1E7E90
SIGS = {
    'task_create': 'ppii>p', 'task_end': 'p', 'rand_f': '>f', 'polar_point': 'fip', 'njPushMatrixEx': '',
    'njPopMatrixEx': '', 'njTranslate': 'pfff', 'translation_screen': 'p>i', 'sprite_draw_here': 'iipi',
}


def _spark(t, life=None, fade=None):
    """a spark's work (0x2C bytes) with its task header (0x18) before it; made from random values. Returns the
    work's address."""
    b = bytearray(0x2C)
    struct.pack_into('<2I', b, 0, t.rng.getrandbits(32), t.u32(0, 0xFFFF))
    struct.pack_into('<3f', b, 8, t.rng.uniform(-30, 30), t.rng.uniform(-40, 40), t.rng.uniform(-2, 2))
    struct.pack_into('<3f', b, 0x14, t.rng.uniform(-2, 2), t.rng.uniform(-2, 2), t.rng.uniform(-2, 2))
    lf = life if life is not None else t.rng.uniform(0.0, 1.5)
    struct.pack_into('<3f', b, 0x20, lf, t.rng.uniform(0.0, 2.0), fade if fade is not None else
                     t.rng.uniform(0.005, 0.03))
    return t.bytes(bytes(0x18) + bytes(b)) + 0x18


def spark_update(t):
    t.ret = None
    if t.u32(0, 3) == 0:
        return [_spark(t, life=t.rng.uniform(0.0, 0.01), fade=0.02)]    # the end
    if t.u32(0, 3) == 0:
        return [_spark(t, life=0.02, fade=0.02)]                        # life equal to fade: it ends
    return [_spark(t)]


def spark_draw(t):
    cam = t.bytes(bytes(0x20))
    t.poke32(cam + 8, t.rng.randint(-500, 500) & 0xFFFFFFFF)
    t.poke32(CAM, cam)
    t.shallow = True
    t.ret = None
    return [_spark(t)]


def spark_create(t):
    _Calls(t)
    t.shallow = True                                   # polar_point works on the matrix: noted, not run
    pos = t.floats(3, -30.0, 30.0)
    return [t.u32(0, 0xFFFF), t.rng.getrandbits(32), pos, t.u32(0, 0xFFFF), t.f(0.0, 4.0), t.f(0.0, 2.0)]
