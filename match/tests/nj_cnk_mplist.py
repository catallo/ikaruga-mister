"""tests for match/src/nj_cnk_mplist.c (tools/difftest.py; match/GUIDE.md says how they are written).

njCnkEasyMultiPlist runs deep: the blend, texture, material, start and strip routines are the programs' (store-queue
blocks in the arena buffers of the buffer record). The lists have 1 to 4 chunks of the kinds blend, tiny (the texture's
id in the next word), material (types 0x10 to 0x17), strips (0x40, 0x41, 0x42 and the 0x43 that draws nothing, flag bytes
random: bit 3 translucent, bit 2 ignore ambient, bit 1, bit 5 the flat model), the null types, a cache chunk (the list ends
there) and a use-the-cache chunk (a kept list is run); near is 0 or not (with near the flag byte has no bit 5: the flat model's near clip
leaves words of the routine's own frame in its blocks, which differ with the depth of the callers' frames); nj_cnk_total is above or not above near; nj_flags
has bit 11 set and clear; the depth queue is on or off. The buffer has 8 entries of 8 words (nj_cnk_mpoly.py's). njCnkEasyMultiDrawModel runs
with the clip test, the vertex list and the polygon list replaced by recorders (njCalcPoint gives the model's centre in view
space: its z is above or below the depth queue's start)."""
import struct

import nj_cnk_plist as P2
import nj_cnk_mpoly as P
from model import _Calls

NJ_FLAGS, TOTAL, DEPTH, CACHE = 0x8C11EB6C, 0x8C130C44, 0x8C130C48, 0x8C130C4C
DQ, DQ_ON, DIFFUSE, AMBIENT, SET = 0x8C11EFA8, 0x8C11EFB4, 0x8C11EA78, 0x8C11EA88, 0x8C130A00
NEAR, VBUF = 0x8C130C40, 0x8C11EB78
NJ_CNK_MODEL_CLIP, NJ_CALC_POINT, VLIST, PLIST = 0x8C0416CC, 0x8C03C588, 0x8C0421D6, 0x8C041D60
COUNTS = {}


def _k(name, n=25):
    c = COUNTS.get(name, 0)
    COUNTS[name] = c + 1
    return c % n


def _pack(v):
    return struct.pack('<%dh' % len(v), *[(x + 0x8000) % 0x10000 - 0x8000 for x in v])


def _strip_body(r, textured, skip):
    ns = r.randrange(1, 3)
    out = []
    for _ in range(ns):
        n = r.randrange(3, 6)
        out.append(n if r.random() < 0.5 else -n)
        for k in range(n):
            out.append(r.randrange(0, 8))
            if textured:
                out += [r.randrange(-32768, 32768), r.randrange(-32768, 32768)]
            if k >= 2:
                out += [r.randrange(-32768, 32768) for _ in range(skip)]
    return ns | skip << 14, out


def _chunks(t, k, noflat):
    r = t.rng
    chunks = []
    for j in range(r.randrange(2, 5)):
        pick = k % 10 if j == 0 else r.randrange(10)
        kind = ('blend', 'tiny', 'material', 'strip0', 'strip1', 'strip2', 'null', 'strip1', 'strip0', 'strip3')[pick]
        flags = r.choice((0, 0x2A, 0x08, 0x20, 0x02, 0x28, 0x0A, 0x04, 0x0C, 0x24, 0x22, 0x26, 0x2E, 0x01, 0x21, 0x11, 0x41, r.getrandbits(8)))
        if noflat:
            flags &= ~0x20
        sign = -0x10000 if flags & 0x80 else 0
        if kind == 'blend':
            out = [(flags << 8 | 1) + sign]
        elif kind == 'null':
            out = [(0, 2, 3, 6, 7, 3, 3)[(k + 2 * j) % 7]]
        elif kind == 'tiny':
            out = [(flags << 8 | 8 | r.randrange(8)) + sign, r.randrange(-32768, 32768)]
        elif kind == 'material':
            ty = 0x10 + r.randrange(8)
            body = [r.randrange(-32768, 32768) for _ in range(r.choice((0, 2, 4, 6)))]
            out = [flags << 8 | ty, len(body)] + body
        else:
            ty = {'strip0': 0x40, 'strip1': 0x41, 'strip2': 0x42, 'strip3': 0x43}[kind]
            fl, body = _strip_body(r, ty != 0x40, r.randrange(4))
            out = [(flags << 8 | ty) + sign, len(body) + 1, fl] + body
        chunks.append(out)
    return chunks


def _build(t, k, noflat):
    r = t.rng
    chunks = _chunks(t, k, noflat)
    out = [x for c in chunks for x in c]
    mode = k % 5
    if mode == 3:
        idx = r.randrange(4)
        head = [x for c in chunks[: r.randrange(0, len(chunks) + 1)] for x in c]
        out = head + [idx << 8 | 4] + [x for c in _chunks(t, k + 1, noflat) for x in c]
    elif mode == 4:
        idx = r.randrange(4)
        kept = [x for c in _chunks(t, k + 2, noflat) for x in c] + [0xFF]
        t.poke32(CACHE + 4 * idx, t.bytes(_pack(kept)))
        head = [x for c in chunks[: r.randrange(0, len(chunks) + 1)] for x in c]
        out = head + [idx << 8 | 5] + out
    out += [0xFF, 0, 0, 0, 0, 0, 0, 0, 0, 0]
    return _pack(out)


def _material(t):
    r = t.rng
    for i in range(4):
        t.pokef(DIFFUSE + 4 * i, r.uniform(0, 1))
        t.pokef(AMBIENT + 4 * i, r.uniform(0, 1))
    for i in range(3):
        t.pokef(SET + 0x54 + 4 * i, r.uniform(0, 1))


def njCnkEasyMultiPlist(t):
    k = _k('njCnkEasyMultiPlist', 240)
    r = t.rng
    P2._setup(t, k)
    t.poke32(0x8C11ECCC, t.words([P._align(t, 32 * 700), 0, P._align(t, 32 * 700), 0]))      # the textured strips take two blocks a vertex
    _material(t)
    t.poke32(DQ_ON, k % 2 if k % 3 else r.randrange(2))
    vbuf = P._vbuf(t, k, True)
    near = 0 if k in (7, 13, 19) else (0, 0, 1, 2, 3)[k % 5] if k < 20 else r.choice((0, 1, 5))
    t.poke32(TOTAL, near + r.choice((-1, 0, 1, 4)) if k % 3 else near + 3)
    if near != 0:                        # the flat model's cut leaves stack words in the blocks: not the same in both frames
        t.poke32(0x8C11EB8C, r.getrandbits(32) & 0x0A00)
    plist = t.bytes(_build(t, k, near != 0))
    return [plist, near, vbuf]


def njCnkEasyMultiDrawModel(t):
    k = _k('njCnkEasyMultiDrawModel')
    r = t.rng
    c = _Calls(t)
    c.replace(NJ_CNK_MODEL_CLIP, 'p', r.choice((0, 0, 1)), 1)
    near_z = r.uniform(5, 30)
    z = r.choice((near_z - 3 - r.uniform(0, 5), near_z + r.uniform(0, 5) + 3))
    c.replace(NJ_CALC_POINT, 'ppp', 0, 2, put=[(2, [struct.unpack('<I', struct.pack('<f', v))[0] for v in (1.0, 2.0, z)])])
    c.replace(VLIST, 'pp', 0, 3)
    c.replace(PLIST, 'pip', 0, 4)
    flags = r.choice((0, 0x100, 0x140, 0x40, 0x40, r.getrandbits(32)))
    radius = r.choice((-1.0, 0.0, 2.0, r.uniform(0.1, 9), r.uniform(0.1, 9)))
    if k % 7 == 3:                       # the model's far edge exactly at the depth queue's start: not in it
        near_z, radius, flags = 12.0, 4.0, flags | 0x40
        c.replace(NJ_CALC_POINT, 'ppp', 0, 2, put=[(2, [struct.unpack('<I', struct.pack('<f', v))[0] for v in (1.0, 2.0, 8.0)])])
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


njCnkEasyMultiPlist.calls = 240
njCnkEasyMultiDrawModel.calls = 60
