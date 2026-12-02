"""tests for match/src/nj_cnk_mvlist.c (tools/difftest.py; match/GUIDE.md says how they are written): as nj_cnk_vlist.py for
the multi-light walker: shallow (the vertex routines write to the store queue), each noted with the list's state (a local:
its 16 bytes are compared), the screen and the head. The chunks have the types the routine knows, 0x23 and others, heads
with and without 0x8000, the 0x0200 flag on a VNNF chunk, indexes both signs, counts both signs; the depth queue is on in
half the calls."""
import struct

SIGS = {
    'njCnkEasyMultiVertexVN': 'ffffb16p>i', 'njCnkEasyMultiVertexVND8': 'ffffb16p>i', 'njCnkEasyMultiVertexVNDepthQueue': 'ffffb16p>i',
    'njCnkEasyMultiVertexVND8DepthQueue': 'ffffb16p>i', 'njCnkEasyMultiVertexVNNF': 'ffffb16ip>i',
    'njCnkEasyMultiVertexVNNFDepthQueue': 'ffffb16ip>i', 'njSqAddress': 'i>i',
}
CALC_VERTEX, NEAR, TOTAL, DQ_ON = 0x8C11EB7C, 0x8C130C40, 0x8C130C44, 0x8C11EFB4
COUNTS = {}


def _k(name):
    c = COUNTS.get(name, 0)
    COUNTS[name] = c + 1
    return c % 25


def _chunk(r, head, nwords, count, index):
    data = [r.getrandbits(32) for _ in range(nwords)]
    return struct.pack('<hhhh', head, nwords + 1, index, count) + b''.join(struct.pack('<I', w) for w in data)


def njCnkEasyMultiVlist(t):
    k = _k('njCnkEasyMultiVlist')
    t.shallow = True
    t.ret = 'r0'
    r = t.rng
    t.poke32(CALC_VERTEX, r.getrandbits(32))
    t.poke32(NEAR, r.getrandbits(8))
    t.poke32(TOTAL, r.getrandbits(8))
    t.poke32(DQ_ON, k % 2)
    types = [0x29, 0x2A, 0x2C, 0x23, 0x22, 0x30, 0x25, 0x2B]
    out = b''
    nchunks = r.randrange(1, 5)
    for j in range(nchunks):
        ty = types[(k + j * 3) % len(types)] if k < 20 else r.choice(types)
        flags = r.choice((0, 0x80, 0x02, 0x82, r.getrandbits(8)))
        head = (flags << 8 | ty)
        if head & 0x8000:
            head -= 0x10000
        count = r.choice((1, 2, 3, 5, -2, 0x7FFF - 0x7F00))
        index = r.choice((0, 1, 2, 5, -3, -1))
        out += _chunk(r, head, r.randrange(1, 12), count, index)
    out += struct.pack('<hh', 0xFF, r.getrandbits(15))
    return [t.bytes(out), t.buf(0x400)]


njCnkEasyMultiVlist.calls = 50
