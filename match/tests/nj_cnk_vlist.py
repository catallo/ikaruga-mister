"""tests for match/src/nj_cnk_vlist.c (tools/difftest.py; match/GUIDE.md says how they are written).

njSqAddress is run deep on addresses in each region of its table (and on each boundary). njCnkEasyVlist is shallow: the
vertex routines write to the store queue (not RAM to the interpreter), so each is noted with its arguments; the list's
state (nj_cnk_vlist), the totals, _nj_calc_vertex_ and the return are compared. The lists have 1 to 4 chunks of the types the
routine knows and others, heads with and without 0x8000, the 0x0200 flag on a VNNF chunk, indexes both signs, counts
both signs."""
import struct

SIGS = {
    'njCnkEasyVertexV': 'p>i', 'njCnkEasyVertexV1': 'p>i', 'njCnkEasyVertexVD8': 'p>i', 'njCnkEasyVertexVN': 'p>i',
    'njCnkEasyVertexVN1': 'p>i', 'njCnkEasyVertexVND8': 'p>i', 'njCnkEasyVertexVNNF': 'pi>i',
    'FUN_8c02dce4': 'i>i', 'njSqAddress': 'i>i',
}
CALC_VERTEX, NEAR, TOTAL = 0x8C11EB7C, 0x8C130C40, 0x8C130C44
COUNTS = {}


def _k(name):
    c = COUNTS.get(name, 0)
    COUNTS[name] = c + 1
    return c % 25


def njSqAddress(t):
    k = _k('njSqAddress')
    t.ret = 'r0'
    r = t.rng
    his = [0x0000, 0x0BFF, 0x0C00, 0x0CFF, 0x0D00, 0x0DFF, 0x0E00, 0x0FFF, 0x1000, 0x108F, 0x1090, 0x1FFF, 0x2000,
           0x9C00, 0x8CD0, 0x4C00]
    hi = his[k % len(his)] if k < 16 else r.choice((r.randrange(0, 0x2000), r.randrange(0xB00, 0x1100)))
    return [(r.getrandbits(3) << 29 | hi << 16 | r.getrandbits(16)) & 0xFFFFFFFF]


def _chunk(r, head, nwords, count, index):
    """a chunk: head, size, index, count, then nwords - 1 words of data (size counts the index and count word)"""
    data = [r.getrandbits(32) for _ in range(nwords)]
    return struct.pack('<hhhh', head, nwords + 1, index, count) + b''.join(struct.pack('<I', w) for w in data)


def njCnkEasyVlist(t):
    k = _k('njCnkEasyVlist')
    t.shallow = True
    t.ret = 'r0'
    r = t.rng
    t.poke32(CALC_VERTEX, r.getrandbits(32))
    t.poke32(NEAR, r.getrandbits(8))
    t.poke32(TOTAL, r.getrandbits(8))
    types = [0x29, 0x2A, 0x2C, 0x2B, 0x22, 0x24, 0x23, 0x30, 0x25, 0x2D]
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
