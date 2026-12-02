"""tests for match/src/nj_cnk_simple_draw.c (tools/difftest.py; match/GUIDE.md says how they are written).

njCnkSimpleMultiDrawModel runs with the clip test, the vertex list and the polygon list replaced by recorders (the Simple
multi-light set's routines are the game's, and the recorders log their arguments): the clip flag and radius pick the clip
(on, off, a model off the view or not), the depth queue flag and the centre's depth (in view space, from njCalcPoint's
recorder) pick the depth queue, and the model's vertex and polygon lists are null or not. njCnkSimpleMultiDrawObject runs
the object tree of nj_cnk_object.py's (njCnkTransformObject is the game's, deep), with the model draw a recorder that
logs the model and the XMTRX, so the draw is the same in both runs."""
import struct

from model import _Calls
import nj_cnk_object as O

SIGS = {'njCnkModelClip': 'p>i', 'njCnkSimpleVlist': 'pp', 'njCnkSimplePlist': 'pip'}
NJ_FLAGS = 0x8C11EB6C
DQ, DQ_ON = 0x8C11EFA8, 0x8C11EFB4
NEAR, VBUF = 0x8C130C40, 0x8C11EB78
NJ_CNK_MODEL_CLIP, NJ_CALC_POINT = 0x8C0416CC, 0x8C03C588
SIMPLE_VLIST, SIMPLE_PLIST, SIMPLE_DRAW = 0x8C043792, 0x8C042D6C, 0x8C0438F2
SIMPLE_ONE_DRAW = 0x8C042CDA                 # njCnkSimpleDrawModel
COUNTS = {}


def _k(name, n=25):
    c = COUNTS.get(name, 0)
    COUNTS[name] = c + 1
    return c % n


def _f(v):
    return struct.unpack('<I', struct.pack('<f', v))[0]


def njCnkSimpleDrawModel(t):
    k = _k('njCnkSimpleDrawModel')
    t.shallow = True
    t.ret = 'r0'
    r = t.rng
    t.poke32(NJ_FLAGS, r.choice((0, 0x100, 0x100, 0x140, r.getrandbits(32))))
    t.poke32(VBUF, t.buf(0x400))
    t.poke32(NEAR, r.getrandbits(4))
    model = t.buf(0x20)
    t.poke32(model, 0 if k % 6 == 5 else t.buf(16))
    t.poke32(model + 4, 0 if k % 4 == 3 else t.buf(16))
    for i in range(3):
        t.pokef(model + 8 + 4 * i, r.uniform(-5, 5))
    t.pokef(model + 0x14, r.choice((-1.0, 0.0, 2.0, r.uniform(0.1, 9), r.uniform(0.1, 9))))
    return [model]


def njCnkSimpleMultiDrawModel(t):
    k = _k('njCnkSimpleMultiDrawModel')
    r = t.rng
    c = _Calls(t)
    c.replace(NJ_CNK_MODEL_CLIP, 'p', r.choice((0, 0, 1)), 1)
    near_z = r.uniform(5, 30)
    z = r.choice((near_z - 3 - r.uniform(0, 5), near_z + r.uniform(0, 5) + 3))
    c.replace(NJ_CALC_POINT, 'ppp', 0, 2, put=[(2, [_f(v) for v in (1.0, 2.0, z)])])
    c.replace(SIMPLE_VLIST, 'pp', 0, 3)
    c.replace(SIMPLE_PLIST, 'pip', 0, 4)
    flags = r.choice((0, 0x100, 0x140, 0x40, 0x40, r.getrandbits(32)))
    radius = r.choice((-1.0, 0.0, 2.0, r.uniform(0.1, 9), r.uniform(0.1, 9)))
    if k % 7 == 3:                       # the model's far edge exactly at the depth queue's start: not in it
        near_z, radius, flags = 12.0, 4.0, flags | 0x40
        c.replace(NJ_CALC_POINT, 'ppp', 0, 2, put=[(2, [_f(v) for v in (1.0, 2.0, 8.0)])])
    t.poke32(NJ_FLAGS, flags)
    t.pokef(DQ, near_z)
    t.poke32(DQ_ON, r.getrandbits(8))
    t.poke32(VBUF, t.buf(0x400))
    t.poke32(NEAR, r.getrandbits(4))
    model = t.buf(0x20)
    t.poke32(model, 0 if k % 6 == 5 else t.buf(16))
    t.poke32(model + 4, 0 if k % 4 == 3 else t.buf(16))
    for i in range(3):
        t.pokef(model + 8 + 4 * i, r.uniform(-5, 5))
    t.pokef(model + 0x14, radius)
    t.ret = 'r0'
    return [model]


def njCnkSimpleMultiDrawObject(t):
    k = COUNTS.get('o', 0)
    COUNTS['o'] = k + 1
    O._xmtrx(t)
    O._stack(t)
    c = O._calls(t)
    O._xreplace(c, SIMPLE_DRAW, t.rng.choice((0, 1)), 8)
    return [O._tree(t, k)]


def njCnkSimpleDrawObject(t):
    k = COUNTS.get('s', 0)
    COUNTS['s'] = k + 1
    O._xmtrx(t)
    O._stack(t)
    c = O._calls(t)
    O._xreplace(c, SIMPLE_ONE_DRAW, t.rng.choice((0, 1)), 9)
    return [O._tree(t, k)]
