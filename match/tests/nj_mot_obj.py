"""tests for match/src/nj_mot_obj.c (tools/difftest.py; match/GUIDE.md says how they are written). The slot in use is made in
memory with the getters the motion's type would pick (the game's own routines), the key arrays of each factor (or none), and
a random object; the matrix routines and interpolations run deep, in both. UNREACHED: none."""
import struct

from nj_matrix import _xmtrx, _stack

ARENA = 0x8CD00000
CUR = 0x8C11F0C8
EVENT_ON, EVENT = 0x8C0DA6D4, 0x8C0DA6D8
GET_POS_SCL, GET_SANG, GET_ANG, GET_QUAT = 0x8C059034, 0x8C0591BA, 0x8C05916C, 0x8C059208
NONE_F, NONE_A = 0x8C059E48, 0x8C059E4C
INT_F3, INT_SPLINE, INT_A3, INT_A1, INT_SA3 = 0x8C0592F2, 0x8C0595D0, 0x8C059410, 0x8C0593C6, 0x8C05949A
COUNT = {}


def _bump(name):
    COUNT[name] = COUNT.get(name, 0) + 1
    return COUNT[name]


def _keys(t, n, fmt, nvals, lo, hi, quat=False):
    data, k = b'', t.u32(0, 3)
    for _ in range(n):
        vals = [t.rng.uniform(lo, hi) if fmt[-1] == 'f' else (t.rng.randrange(0, 60000) if fmt == 'HH' else t.rng.randrange(-30000, 30000)) for _ in range(nvals)]
        data += struct.pack('<' + fmt, k, *vals)
        k += t.u32(1, 30)
    return t.bytes(data), k


def _object(t, flags):
    r = t.rng
    return t.bytes(struct.pack('<II3f3i3fIIf', flags, 0, *[r.uniform(-9, 9) for _ in range(3)],
                               *[r.randrange(-70000, 70000) for _ in range(3)], *[r.uniform(0.2, 3) for _ in range(3)],
                               0, 0, r.uniform(-1, 1)))


def _slot(t, kind, lack=None):
    """kind: 0 short angles, 1 angles, 2 quaternion, 3 no angles; each factor lacks its keys when it is in lack"""
    r = t.rng
    n = t.u32(2, 5)
    lack = lack or ()
    pos, end = _keys(t, n, 'I3f', 3, -50, 50)
    scl, _ = _keys(t, n, 'I3f', 3, 0.2, 3)
    ang = 0
    if kind == 0:
        ang, _ = _keys(t, n, 'H3h', 3, 0, 0)
    elif kind == 1:
        ang, _ = _keys(t, n, 'I3i', 3, 0, 0)
    elif kind == 2:
        ang, _ = _keys(t, n, 'I4f', 4, -1, 1)
    ev, _ = _keys(t, n, 'HH', 1, 0, 0)
    ps = [0 if i in lack else v for i, v in enumerate((pos, ang if kind != 3 else 0, scl, ev))] + [0] * 4
    s = t.buf(0x48)
    o = s - ARENA
    p = t.words(ps)
    nb = t.words([n] * 8)
    getters = {0: (GET_POS_SCL, 0, GET_SANG, 0), 1: (GET_POS_SCL, GET_ANG, 0, 0), 2: (GET_POS_SCL, 0, 0, GET_QUAT),
               3: (GET_POS_SCL, NONE_A, 0, 0)}[kind]
    gp, ga, gs, gq = getters
    struct.pack_into('<III', t.mem, o, 0, 0, 0)
    struct.pack_into('<II', t.mem, o + 0x0c, p, nb)
    struct.pack_into('<f', t.mem, o + 0x14, r.uniform(0, end + 2))
    struct.pack_into('<I', t.mem, o + 0x1c, 0)
    struct.pack_into('<5I', t.mem, o + 0x24, r.choice((INT_F3, INT_SPLINE)), INT_A3, INT_A1, INT_SA3, gp)
    struct.pack_into('<I', t.mem, o + 0x34, gp)
    struct.pack_into('<I', t.mem, o + 0x38, ga)
    struct.pack_into('<I', t.mem, o + 0x3c, GET_POS_SCL)
    struct.pack_into('<I', t.mem, o + 0x40, gq)
    struct.pack_into('<I', t.mem, o + 0x44, gs)
    t.poke32(CUR, s)
    return s


def _flags(t, k):
    f = 0x40 if k % 5 == 0 else 0
    if (k // 2) % 2:
        f |= 0x20
    if (k // 3) % 2:
        f |= 0x400
    if (k // 5) % 2:
        f |= 8
    return f


def _node(t):
    k = _bump('node')
    kind = k % 4
    lack = [i for i in range(4) if t.rng.random() < 0.2]
    if (k // 4) % 2 and k % 3:
        lack.append(1)
    if k % 3 == 1:
        lack.append(3)
    s = _slot(t, kind, lack)
    if k % 4 != 3:
        t.poke32(EVENT_ON, 1)
        t.poke32(EVENT, t.rng.getrandbits(16))
    return k


def njGetMotionNodeData(t):
    k = _node(t)
    t.ret = 'r0'
    return [_object(t, _flags(t, k)), t.buf(12), t.buf(12), t.buf(12), t.buf(16)]


def njMotionTransformEx(t):
    k = _node(t)
    _xmtrx(t)
    _stack(t)
    return [_object(t, _flags(t, k))]


def njChangeMotionObject(t):
    k = _bump('chg')
    if k % 3:
        t.poke32(EVENT_ON, 1)
    t.poke32(EVENT, t.rng.getrandbits(16))
    return [_object(t, t.rng.getrandbits(8))]


def njGetMotionEventFlag(t):
    t.poke32(EVENT_ON, t.rng.choice((0, 1)))
    t.ret = 'r0'
    return []


def _motion(t):
    types = (0x25, 0x21, 0x23, 0x01, 0x2005, 0x8025, 0x4a, 0x2, 0x0, 0x29, 0x2001, 0x8001)
    k = _bump('mot')
    ty = types[k % len(types)]
    inp = t.rng.choice((0x3, 0x43, 0x42, 0x2))
    return t.bytes(struct.pack('<IIHH', t.buf(8), t.u32(1, 500), ty, inp))


def njStartMotionObj(t):
    t.poke32(CUR, t.buf(0x48))
    return [_motion(t) if t.u32(0, 6) else 0, t.f(0, 400)]


def njStartMotionObjEx(t):
    t.poke32(CUR, t.buf(0x48))
    return [_motion(t) if t.u32(0, 6) else 0, t.f(0, 400)]


def njMotionNoFactor(t):
    t.ret = 'r0'
    return [t.buf(12)]


def njMotionNoAngle(t):
    t.ret = 'r0'
    return [t.buf(12)]
njGetMotionNodeData.calls = 60
