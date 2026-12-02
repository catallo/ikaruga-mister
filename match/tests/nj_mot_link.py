"""tests for match/src/nj_mot_link.c (tools/difftest.py; match/GUIDE.md says how they are written). njPushPopMotionLink is Sega's
_njPushPopMotionLink (named without the underscore, which difftest skips). A tree of 1 to 3 siblings of 0 to 2 children (depth 2),
objects with and without models and with the hide flag, the motion slot made as nj_mot_obj's tests make it; the matrix routines,
motion getters and callbacks run deep; the model draw routine and the callback are recorders (they log the object, the model and
the XMTRX, so that the placing leaves a trace). njDrawMotionLink is tested shallow: the routines it falls into are noted."""
import struct

from model import _Calls
from nj_matrix import _xmtrx, _stack
from nj_mot_obj import _slot, EVENT_ON, EVENT, _bump
from nj_cnk_object import _xrecorder, _calls

SIGS = {'njStartMotionObj': 'pf', 'njPushPopMotionLink': 'p', 'njSetCurShapeInfoSlot': 'i',
        'njStartShapeEx': 'pf', 'njCnkPushPopShape': 'p'}
DRAW = 0x8C11F0D8
CALLBACK = 0x8C0DA6A8
ARENA = 0x8CD00000


def _tree(t, depth=0):
    r = t.rng
    objs = []
    for _ in range(r.randrange(1, 4)):
        child = _tree(t, depth + 1) if depth < 2 and r.random() < 0.5 else 0
        fl = r.choice((0, 0, 0x40, 0x20, 0x400, 0x41))
        if r.random() < 0.35:
            fl |= 8
        model = t.buf(8) if r.random() < 0.8 else 0
        objs.append([fl, model, child])
    addrs = []
    for fl, model, child in reversed(objs):
        sib = addrs[-1] if addrs else 0
        data = struct.pack('<II3f3i3fIIf', fl, model, *[r.uniform(-9, 9) for _ in range(3)],
                           *[r.randrange(-70000, 70000) for _ in range(3)], *[r.uniform(0.2, 3) for _ in range(3)],
                           child, sib, r.uniform(-1, 1))
        addrs.append(t.bytes(data))
    return addrs[-1]


def njPushPopMotionLink(t):
    k = _bump('pp')
    _xmtrx(t)
    _stack(t)
    c = _calls(t)
    _slot(t, k % 4, [3] if k % 3 == 1 else [])
    if k % 2:
        t.poke32(EVENT_ON, 1)
        t.poke32(EVENT, t.rng.getrandbits(16))
    t.poke32(DRAW, _xrecorder(c, 0, 5))
    if k % 3:
        t.poke32(CALLBACK, _xrecorder(c, 0, 6))
    return [_tree(t)]


def njDrawMotionLink(t):
    t.shallow = True
    return [t.buf(0x40), t.buf(0x20), t.f(0.0, 60.0), t.words([0x8C042332]) if False else t.u32(0x8C000000, 0x8C100000)]


def njCnkDrawShapeMotion(t):
    """shallow: the motion (or none), the shape (or none), the two frames and the draw routine (a made-up address; it is only
    stored): the callees are noted with their arguments. The motion routine is 8C11F120's and the draw is at the state's +0xc."""
    t.shallow = True
    motion = 0 if t.rng.random() < 0.3 else t.buf(0x20)
    shape = 0 if t.rng.random() < 0.4 else t.buf(0x20)
    draw = t.rng.choice((0, 0x8C0A1234, t.rng.getrandbits(32)))
    return [t.buf(0x60), motion, shape, t.f(0.0, 40.0), t.f(0.0, 40.0), draw]
