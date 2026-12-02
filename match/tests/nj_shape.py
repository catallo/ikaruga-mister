"""tests for match/src/nj_shape.c (tools/difftest.py; match/GUIDE.md says how they are written). The compact shapes: the slot in
use (8C11F114) points at a slot the test makes; a shape list of 4 to 8 shapes in 1 to 3 key groups, each shape with a list of
key vertex chunks (every kind a key may be, or one it may not); the shape buffer's places with stamps that are the slot's or
not. njCnkPushPopShape and njSetShapeVlistSub are Sega's _njCnkPushPopShape and _njSetShapeVlistSub (named without the
underscore, which difftest skips). The key search, the interpolation, the matrix routines and the motion's getters run deep, in
both; the model draw routine and the callback are recorders (nj_mot_link's)."""
import struct

from nj_matrix import _xmtrx, _stack
from nj_mot_obj import _slot, EVENT_ON, EVENT
from nj_cnk_object import _xrecorder, _calls

ARENA = 0x8CD00000
CUR, BUF, LIST, MOTION = 0x8C11F114, 0x8C11F118, 0x8C11F11C, 0x8C11F120
DRAW = 0x8C11F0D8
CALLBACK = 0x8C0DA6A8
COUNT = {}
# a model's vertex chunk types and what a vertex of each has: a position; +2 a normal; +4 a colour; +8 a word of flags
MODEL = {34: 1, 35: 5, 36: 9, 41: 3, 42: 7, 43: 11, 44: 11}
# a key chunk's types and the words a vertex of each takes: floats (f) and colours (c)
KEY = {34: 'fff', 35: 'fffc', 41: 'ffffff', 42: 'ffffffc', 0x80: 'fff', 0x81: 'fffc', 0x82: 'c'}


def _bump(name):
    COUNT[name] = COUNT.get(name, 0) + 1
    return COUNT[name]


def _key_chunk(t, ktype, count, spare=0):
    """a key vertex chunk: its type (junk above it), its size in words (spare more than the vertices take), the values"""
    r = t.rng
    form = KEY.get(ktype, 'fff')
    data = struct.pack('<BBH', ktype, r.getrandbits(8), count * len(form) + spare)
    for _ in range(count + 1):
        for c in form:
            data += struct.pack('<f', r.uniform(-90, 90)) if c == 'f' else bytes(r.getrandbits(8) for _ in range(4))
    return t.bytes(data)


def _shapes(t, lists, ktypes, count, groups=None):
    """a shape list of n shapes, each with `lists` key vertex chunks of the types given (one for each list); the group of
    each shape; returns the list's address and the number of shapes. nj_shape_list is set"""
    r = t.rng
    n = t.u32(4, 8)
    recs = b''
    for s in range(n):
        cv = t.words([_key_chunk(t, ktypes[i], count, r.randrange(0, len(KEY.get(ktypes[i], 'fff')))) for i in range(lists)])
        recs += struct.pack('<IHH', cv, groups[s] if groups else r.randrange(0, 3), r.getrandbits(16))
    lst = t.words([t.bytes(recs), n])
    t.poke32(LIST, lst)
    return lst, n


def _keys(t, shapes, n=None):
    """keys of a vertex chunk: rising frames, a shape's number each; returns the address, the count and the last frame"""
    n = n or t.u32(1, 6)
    data, k = b'', t.u32(0, 3)
    for _ in range(n):
        data += struct.pack('<II', k, t.rng.randrange(0, shapes))
        k += t.u32(1, 30)
    return t.bytes(data), n, k


def _info(t, node=0, nb=0, keys=0, frame=0.0, stamp=None):
    s = t.buf(0x1c)
    stamp = t.rng.getrandbits(32) if stamp is None else stamp
    struct.pack_into('<IfIIII', t.mem, s - ARENA, node, frame, t.u32(1, 900), nb, keys, stamp)
    t.poke32(CUR, s)
    return s, stamp


def _places(t, stamp, fresh):
    """the shape buffer: three groups' places; a place has the slot's stamp (found already: kept) unless fresh"""
    r = t.rng
    data = b''
    for g in range(3):
        st = stamp if not fresh and r.random() < 0.6 else (stamp ^ (1 << r.randrange(32)))
        data += struct.pack('<IIIf', st, r.randrange(0, 4), r.randrange(0, 4), r.uniform(0, 1))
    b = t.bytes(data)
    t.poke32(BUF, b)
    return b


def njSetNextShapeNodeEx(t):
    nodes = t.words([t.rng.getrandbits(32) for _ in range(8)])
    _info(t, node=nodes + 8 * t.u32(0, 2))
    return []


def njStartShapeEx(t):
    _info(t)
    mdata = t.words([t.rng.getrandbits(32) for _ in range(4)])
    return [t.words([mdata, t.u32(1, 900), t.rng.getrandbits(32)]), t.f(0.0, 900.0)]


def njSetCurShapeInfoPtr(t):
    return [t.buf(0x1c)]


def njSetCurShapeInfoSlot(t):
    return [t.u32(0, 1)]


def njGetShapeGroupID(t):
    """the first key's shape's group; its place found (the keys searched at the frame) or kept"""
    k = _bump('group')
    lst, n = _shapes(t, 1, [34], 1)
    keys, nk, end = _keys(t, n)
    rec = t.bytes(struct.pack('<IHH', keys, nk, 0))
    s, stamp = _info(t, keys=rec, frame=t.rng.uniform(0, end + 3))
    _places(t, stamp, k % 3 == 0)
    return []


def _vertex_chunk(t, mtype, count):
    """a model's vertex chunk's vertices, count of them and one more (junk): the address"""
    what = MODEL.get(mtype, 1)
    words = 3 + (3 if what & 2 else 0) + (1 if what & 4 else 0) + (1 if what & 8 else 0)
    return t.buf(4 * words * (count + 1)), words


def _pairs():
    """the model's type and the keys' for call k: every model type with a key type, every key type, and the ones that are
    none (a model type that is none is left before the keys are looked at)"""
    m, q = [34, 35, 36, 41, 42, 43, 44], [34, 35, 41, 42, 0x80, 0x81, 0x82]
    p = [(m[i % 7], q[i % 7]) for i in range(7)] + [(33, 34), (34, 33), (45, 0x82), (41, 0x83)]
    p += [(m[i % 7], q[(i * 3 + 1) % 7]) for i in range(14)]
    return p


def njSetShapeVlist(t):
    k = _bump('vlist')
    mtype, ktype = _pairs()[(k - 1) % 25]
    count = t.u32(1, 5)
    lst, n = _shapes(t, 3, [ktype] * 3, count)
    keys, nk, end = _keys(t, n)
    rec = t.bytes(struct.pack('<IHH', keys, nk, t.u32(0, 2)))
    s, stamp = _info(t, keys=rec)
    b = _places(t, stamp, False)
    struct.pack_into('<I', t.mem, s - ARENA + 0x18, t.u32(0, 2))
    dst, _ = _vertex_chunk(t, mtype, count)
    return [dst, mtype | t.rng.getrandbits(8) << 8]


def njSetShapeVlistSub(t):
    """what a vertex has and what is written, in every mix; 1 to 6 vertices"""
    k = _bump('sub')
    r = t.rng
    has = (k % 16) or 1
    wr = (k * 5 // 16 + k) % 8 << 4
    if k % 6 == 0:
        has, wr = 15, 0x70
    if k % 5 == 0:
        has |= 0x8000
    count = t.u32(1, 6)
    words = sum(x for bit, x in ((1, 3), (2, 3), (4, 1), (8, 1)) if has & bit) or 1
    dst = t.buf(4 * words * (count + 1))
    srcs = []
    for _ in range(2):
        data = b''
        for _ in range(count + 1):
            if has & 1 and wr & 0x10:
                data += struct.pack('<3f', *[r.uniform(-90, 90) for _ in range(3)])
            if has & 2 and wr & 0x20:
                data += struct.pack('<3f', *[r.uniform(-1, 1) for _ in range(3)])
            if has & 4 and wr & 0x40:
                data += bytes(r.getrandbits(8) for _ in range(4))
        srcs.append(t.bytes(data + bytes(16)))
    rate = r.choice((0.0, 1.0, r.uniform(0, 1), r.uniform(0, 1), r.uniform(-0.5, 1.5)))
    return [dst, srcs[0], srcs[1], (has | wr) << 16 | count, t.f(rate, rate)]


def _model(t, n, shapes, lists):
    """a model with n vertex chunks, and the keys' records for them (each chunk's keys and its list): the model, the records"""
    r = t.rng
    vl, recs = b'', b''
    ktypes = []
    for i in range(n):
        mtype = r.choice(list(MODEL))
        count = 3
        what = MODEL[mtype]
        words = 3 + (3 if what & 2 else 0) + (1 if what & 4 else 0) + (1 if what & 8 else 0)
        vl += struct.pack('<BBHHH', mtype, r.getrandbits(8), 1 + words * count, r.getrandbits(16), count)
        vl += bytes(r.getrandbits(8) for _ in range(4 * words * count))
        keys, nk, end = _keys(t, shapes)
        recs += struct.pack('<IHH', keys, nk, r.randrange(0, lists))
    vl += struct.pack('<I', 0xFF) + bytes(64)
    return t.words([t.bytes(vl), 0, 0, 0, 0, 0]), t.bytes(recs + bytes(16))


def njCalcShapeVlist(t):
    """a model of 0 to 4 vertex chunks of three vertices, written over from the shapes (the keys' lists all positions)"""
    k = _bump('calc')
    n = (k - 1) % 5
    lst, shapes = _shapes(t, 3, [34, 34, 34], 3)
    model, recs = _model(t, n, shapes, 3)
    s, stamp = _info(t, nb=n, keys=recs, frame=t.rng.uniform(0, 60))
    _places(t, stamp, k % 2 == 0)
    return [model]


def _tree(t, nodes, depth=0):
    """1 to 3 siblings of 0 to 2 children (depth 2): flags (no translation, rotation, scale; the other order; a quaternion;
    hidden; out of the shape), a model or none"""
    r = t.rng
    objs = []
    for _ in range(r.randrange(1, 4)):
        child = _tree(t, nodes, depth + 1) if depth < 2 and r.random() < 0.5 else 0
        fl = r.choice((0, 0, 1, 2, 4, 7, 0x20, 0x400, 0x420, 0x40))
        if r.random() < 0.3:
            fl |= 8
        if r.random() < 0.3:
            fl |= 0x80
        model = t.words([t.buf(64), 0]) if r.random() < 0.8 else 0
        objs.append([fl, model, child])
    addrs = []
    for fl, model, child in reversed(objs):
        sib = addrs[-1] if addrs else 0
        data = struct.pack('<II3f3i3fIIf', fl, model, *[r.uniform(-9, 9) for _ in range(3)],
                           *[r.randrange(-70000, 70000) for _ in range(3)], *[r.uniform(0.2, 3) for _ in range(3)],
                           child, sib, r.uniform(-1, 1))
        addrs.append(t.bytes(data))
    return addrs[-1]


def njCnkPushPopShape(t):
    """the tree with a motion (and its events) or none; the shape motion's nodes with keys (of no vertex chunk: the models'
    vertices are njCalcShapeVlist's tests) or none"""
    k = _bump('pp')
    r = t.rng
    _xmtrx(t)
    _stack(t)
    c = _calls(t)
    if k % 3:
        _slot(t, k % 4, [3] if k % 2 else [])
        t.poke32(MOTION, t.buf(16))
        if k % 2 == 0:
            t.poke32(EVENT_ON, 1)
            t.poke32(EVENT, r.getrandbits(16))
    else:
        t.poke32(MOTION, 0)
        if k % 2:
            t.poke32(EVENT_ON, 1)
    t.poke32(DRAW, _xrecorder(c, 0, 5))
    if k % 4:
        t.poke32(CALLBACK, _xrecorder(c, 0, 6))
    nodes = t.words([x for _ in range(64) for x in ((t.buf(16) if r.random() < 0.5 else 0), 0)])
    s, stamp = _info(t, node=nodes, nb=0, keys=0)
    _shapes(t, 1, [34], 1)
    _places(t, stamp, True)
    return [_tree(t, nodes)]
