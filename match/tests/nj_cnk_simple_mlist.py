"""tests for match/src/nj_cnk_simple_mlist.c (tools/difftest.py; match/GUIDE.md says how they are written).

njCnkSimpleMultiPlist runs deep: the blend, texture, material, colour and start routines, njEndVertex and the recursion (the
use-the-cache chunk) are the programs' own; the store-queue blocks go to the buffers of the buffer record. The fourteen strip
routines (njCnkSimpleMulti..., not yet in match/src) are recorders, each noting its arguments: the colour factors the caller
passes in fr4 onwards (seven for the plain and diffuse forms, four for the environment forms, five or eight for the textured
ones with the scale first), the list pointer, the vertex buffer, the flags word and the block the start routine returned.
The lists have 2 to 4 chunks of the kinds blend, texture (its id in the next word), material (types 0x10 to 0x3F), strips (0x40,
0x41, 0x42 and the 0x43 that draws nothing) with flag bytes covering bit 6 (the environment and textured forms), bits 3, 1, 5
(translucent, the colour modes, the flat model) and bit 2 (ignore ambient); null types; a cache chunk (the list ends there) and
a use-the-cache chunk (a kept list is run). near is 0 or not; nj_cnk_total above or not above near; nj_flags has bits 9 and 11
set and clear; the depth queue is on or off; the attribute words are random (bit 11 changes the flag byte). The recorders
return 0 or a value, so njEndVertex is called or not.

njCnkSimpleMultiVlist: as nj_cnk_mvlist.py for the Simple multi-light walker: shallow (the vertex routines write to the store
queue), each noted with the list's record (a local: its 16 bytes are compared), the screen and the head. The chunks have the
types the routine knows (0x29, 0x2A, 0x2C), others, heads with and without 0x8000, the 0x0200 flag on a VNNF chunk, indexes
both signs, counts both signs; the depth queue is on in every other call."""
import struct

import nj_cnk_plist as P2
from model import _Calls

SIGS = {
    'njCnkSimpleMultiVertexVN': 'ffffb16p>i', 'njCnkSimpleMultiVertexVND8': 'ffffb16p>i',
    'njCnkSimpleMultiVertexVNDepthQueue': 'ffffb16p>i', 'njCnkSimpleMultiVertexVND8DepthQueue': 'ffffb16p>i',
    'njCnkSimpleMultiVertexVNNF': 'ffffb16ip>i', 'njCnkSimpleMultiVertexVNNFDepthQueue': 'ffffb16ip>i',
    'njSqAddress': 'i>i',
}
CALC_VERTEX, NEAR, TOTAL, DQ_ON = 0x8C11EB7C, 0x8C130C40, 0x8C130C44, 0x8C11EFB4
COUNTS = {}

NJ_FLAGS, ATTR_AND, ATTR_OR = 0x8C11EB6C, 0x8C11EB88, 0x8C11EB8C
DEPTH, CACHE, NJ_BUF, NJ_END = 0x8C130C48, 0x8C130C4C, 0x8C11ECCC, 0x8C11EF38
DIFFUSE, AMBIENT, MAT_B = 0x8C11EAA0, 0x8C11EAB0, 0x8C130B20   # the set's ambient colour is at MAT_B + 0x54

# the strip routines (name, address, the signature: the floats, then the list pointer, the buffer, the flags, the block)
STRIPS = (
    ('njCnkSimpleMultiPolygon', 0x8C043EB4, 'fffffffppip'),
    ('njCnkSimpleMultiPolygonClip', 0x8C044090, 'fffffffppip'),
    ('njCnkSimpleMultiPolygonDiffEnv', 0x8C0443E4, 'fffffffppip'),
    ('njCnkSimpleMultiPolygonDiffEnvClip', 0x8C044764, 'fffffffppip'),
    ('njCnkSimpleMultiPolygonEnv', 0x8C044BB4, 'ffffppip'),
    ('njCnkSimpleMultiPolygonEnvClip', 0x8C045114, 'ffffppip'),
    ('njCnkSimpleMultiTexture', 0x8C0458BC, 'fffffppip'),
    ('njCnkSimpleMultiTextureClip', 0x8C045B20, 'fffffppip'),
    ('njCnkSimpleMultiTextureDiff', 0x8C045F4C, 'ffffffffppip'),
    ('njCnkSimpleMultiTextureDiffClip', 0x8C0462CC, 'ffffffffppip'),
    ('njCnkSimpleMultiTextureDiffEnv', 0x8C046744, 'fffffffppip'),
    ('njCnkSimpleMultiTextureDiffEnvClip', 0x8C046AC4, 'fffffffppip'),
    ('njCnkSimpleMultiTextureEnv', 0x8C0479E8, 'ffffppip'),
    ('njCnkSimpleMultiTextureEnvClip', 0x8C047F54, 'ffffppip'),
)

# the flag bytes (the head's high byte): bit 6 picks the environment and textured forms, 3, 1 and 5 the colour modes, 2 the
# ambient, 0x80 is the sign
FLAGS = (0x00, 0x2A, 0x08, 0x20, 0x02, 0x28, 0x0A, 0x04, 0x0C, 0x24, 0x22, 0x26, 0x2E, 0x01, 0x21, 0x11, 0x41, 0x40, 0x48,
         0x60, 0x6A, 0x62, 0x4C, 0x44, 0x80, 0xC0, 0x6E, 0x2F, 0x4A, 0x42, 0x4E)


def _k(name):
    c = COUNTS.get(name, 0)
    COUNTS[name] = c + 1
    return c % 25


def _chunk(r, head, nwords, count, index):
    data = [r.getrandbits(32) for _ in range(nwords)]
    return struct.pack('<hhhh', head, nwords + 1, index, count) + b''.join(struct.pack('<I', w) for w in data)


def njCnkSimpleMultiVlist(t):
    k = _k('njCnkSimpleMultiVlist')
    t.shallow = True
    t.ret = 'r0'
    r = t.rng
    t.poke32(CALC_VERTEX, r.getrandbits(32))
    t.poke32(NEAR, r.getrandbits(8))
    t.poke32(TOTAL, r.getrandbits(8))
    t.poke32(DQ_ON, k % 2)
    types = [0x29, 0x2A, 0x2C, 0x23, 0x22, 0x30, 0x25, 0x2B, 0x2D]
    out = b''
    nchunks = r.randrange(1, 5)
    for j in range(nchunks):
        ty = types[(k + j * 3) % len(types)] if k < 20 else r.choice(types)
        flags = r.choice((0, 0x80, 0x02, 0x82, 0x01, 0x03, r.getrandbits(8)))
        head = (flags << 8 | ty)
        if head & 0x8000:
            head -= 0x10000
        count = r.choice((1, 2, 3, 5, -2, 0x7FFF - 0x7F00))
        index = r.choice((0, 1, 2, 5, -3, -1))
        out += _chunk(r, head, r.randrange(1, 12), count, index)
    out += struct.pack('<hh', 0xFF, r.getrandbits(15))
    return [t.bytes(out), t.buf(0x400)]


njCnkSimpleMultiVlist.calls = 50


# ---- njCnkSimpleMultiPlist ----

def _pk(name, n):
    c = COUNTS.get(name, 0)
    COUNTS[name] = c + 1
    return c % n


def _align(t, n):
    a = t.buf(n + 32)
    return a + (-a) % 32


def _pack(v):
    return struct.pack('<%dh' % len(v), *[(x + 0x8000) % 0x10000 - 0x8000 for x in v])


def _chunks(t, k):
    """the chunks of a polygon list, as words: blend, texture, material, the strips of the kinds (the 0x43 draws nothing),
    null types; the flag bytes cycle through FLAGS (k picks the first chunk's kind)"""
    r = t.rng
    chunks = []
    for j in range(r.randrange(2, 5)):
        pick = k % 10 if j == 0 else r.randrange(10)
        kind = ('blend', 'tiny', 'material', 'strip0', 'strip1', 'strip2', 'null', 'strip1', 'strip0', 'strip3')[pick]
        flags = FLAGS[(k + j) % len(FLAGS)] if r.random() < 0.6 else r.choice(FLAGS + (r.getrandbits(8),))
        if j == 0:
            # the first chunk is a strip whose flag byte is k's combination of bits 6, 3, 1, 5, 2 (all 32 in turn), its kind
            # the textured or plain one by k's third: every colour mode, with and without bit 6, ignore-ambient, in turn
            c = (k // 4) % 32            # (k % 4 picks near: independent of these bits)
            flags = ((0x40 if c & 1 else 0) | (0x08 if c & 2 else 0) | (0x02 if c & 4 else 0) | (0x20 if c & 8 else 0)
                     | (0x04 if c & 16 else 0) | (0x80 if r.random() < 0.2 else 0))
            kind = ('strip1', 'strip0', 'strip2')[r.randrange(3)]
        if kind == 'blend':
            out = [flags << 8 | 1]
        elif kind == 'null':
            out = [(0, 2, 3, 6, 7)[(k + 2 * j) % 5]]
        elif kind == 'tiny':
            out = [flags << 8 | 8 | r.randrange(8), r.randrange(-32768, 32768)]
        elif kind == 'material':
            body = [r.randrange(-32768, 32768) for _ in range(r.choice((0, 2, 4, 6)))]
            out = [flags << 8 | 0x10 + r.randrange(48), len(body)] + body
        else:
            ty = {'strip0': 0x40, 'strip1': 0x41, 'strip2': 0x42, 'strip3': 0x43}[kind]
            body = [r.randrange(-32768, 32768) for _ in range(r.randrange(1, 9))]
            out = [flags << 8 | ty, 1 + len(body), r.getrandbits(16)] + body     # the size counts the flag word
        chunks.append(out)
    return chunks


def _build(t, k):
    r = t.rng
    chunks = _chunks(t, k)
    out = [x for c in chunks for x in c]
    mode = k % 5
    if mode == 3:
        # a cache chunk: the list ends there; the chunks after it are the cached list (never run here)
        idx = r.randrange(4)
        head = [x for c in chunks[: r.randrange(0, len(chunks) + 1)] for x in c]
        out = head + [idx << 8 | 4] + [x for c in _chunks(t, k + 1) for x in c]
    elif mode == 4:
        # a use-the-cache chunk: the kept list (its own chunks, ended) is run, then the rest of this list
        idx = r.randrange(4)
        kept = [x for c in _chunks(t, k + 2) for x in c] + [0xFF]
        t.poke32(CACHE + 4 * idx, t.bytes(_pack(kept)))
        head = [x for c in chunks[: r.randrange(0, len(chunks) + 1)] for x in c]
        out = head + [idx << 8 | 5] + out
    out += [0xFF, 0, 0, 0, 0, 0, 0, 0, 0, 0]
    return _pack(out)


def njCnkSimpleMultiPlist(t):
    k = _pk('njCnkSimpleMultiPlist', 240)
    r = t.rng
    P2._setup(t, k)                     # the parameter record and texture tables the texture and start routines read
    t.poke32(NJ_BUF, t.words([_align(t, 32 * 700), 0, _align(t, 32 * 700), 0]))
    t.poke32(NJ_END, 0)
    flags = r.getrandbits(32) & ~0x800 & ~0x200
    flags |= (0x800 if (k // 16) % 2 else 0) | (0x200 if r.random() < 0.5 else 0)
    t.poke32(NJ_FLAGS, flags)
    if k % 3 == 0:                      # the attribute words leave the flag byte as it is (the flag byte then picks the form)
        t.poke32(ATTR_AND, 0xFFFFFFFF)
        t.poke32(ATTR_OR, 0)
    else:
        t.poke32(ATTR_AND, r.getrandbits(32))
        t.poke32(ATTR_OR, r.getrandbits(32))
    t.poke32(DQ_ON, k % 2 if k % 3 else r.randrange(2))
    t.poke32(DEPTH, 0)
    for i in range(4):
        t.pokef(DIFFUSE + 4 * i, r.uniform(0, 1))
        t.pokef(AMBIENT + 4 * i, r.uniform(0, 1))
    for i in range(3):
        t.pokef(MAT_B + 0x54 + 4 * i, r.uniform(0, 1))
    near = 0 if k in (7, 13, 19) else (0, 0, 1, 2, 3)[k % 5] if k < 20 else (0 if k % 4 == 0 else (1, 2, 5)[k % 3])
    t.poke32(TOTAL, near + r.choice((-1, 0, 1, 4)) if k % 3 else near + 3)
    c = _Calls(t)
    for tag, (name, addr, sig) in enumerate(STRIPS, 1):
        c.replace(addr, sig, r.choice((0, 0, 0x2468, 0x7EF0ABC)), tag)
    plist = t.bytes(_build(t, k))
    return [plist, near, t.buf(0x400)]


njCnkSimpleMultiPlist.calls = 240
