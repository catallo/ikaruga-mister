"""tests for match/src/shape_pts.c (tools/difftest.py; match/GUIDE.md says how they are written). The shape's points and
matrix are its own memory (a junk buffer with the place of each point left for the routine); point_to_field and the
matrix save run as the game's. shape_draw is shallow: the draw's set-up, the shape list and the draw are noted with their
arguments, and the scene's pointer (8C1E3D2C) points at a buffer of the model set's words (+0x8C and +0x94)."""
import struct

from common import ARENA

SCENE = 0x8C1E3D2C
SIGS = {'FUN_8c07a9fc': 'ipp', 'njSetShapeList': 'p', 'njCnkEasyDrawShapeMotion': 'pppf'}
_CALLS = [0]


def _next():
    _CALLS[0] += 1
    return (_CALLS[0] - 1) % 25


def _shape(t):
    """a shape's work (0x700 bytes of junk)"""
    return t.buf(0x700)


def shape_matrix_save(t):
    t.ret = None
    return [_shape(t)]


def shape_points_a(t):
    t.ret = None
    return [_shape(t)]


def shape_points_b(t):
    t.ret = None
    return [_shape(t)]


def shape_draw(t):
    k = _next()
    t.shallow = True
    t.ret = None
    scene = t.buf(0x100)
    struct.pack_into('<II', t.mem, scene - ARENA + 0x8C, t.u32(0, 0xFFFFFF), t.u32(0, 0xFFFFFF))
    struct.pack_into('<I', t.mem, scene - ARENA + 0x94, t.u32(0, 0xFFFFFF))
    t.poke32(SCENE, scene)
    s = _shape(t)
    t.poke8(s + 0x1AA, k % 3)
    struct.pack_into('<f', t.mem, s - ARENA + 0x1AC, t.rng.uniform(0, 30))
    return [s]
