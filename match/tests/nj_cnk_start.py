"""tests for match/src/nj_cnk_start.c (tools/difftest.py; match/GUIDE.md says how they are written). The store queues are
not RAM to the interpreter, so the buffers of the buffer record are in the arena. The parameter block is random words; the
texture list (the block's word 10 points to a pointer to the entries, 12 bytes each, whose word 2 points to the descriptor)
has 4 entries. The mode flags have each of bits 10 and 12 set and clear."""
import struct

NJ_PARAM, NJ_BUF, NJ_END, NJ_FLAGS, OVERRIDE = 0x8C11ECC8, 0x8C11ECCC, 0x8C11EF38, 0x8C11EB6C, 0x8C11EBA0
COUNTS = {}


def _k(name):
    c = COUNTS.get(name, 0)
    COUNTS[name] = c + 1
    return c % 25


def _param(t, tex=False):
    r = t.rng
    words = [r.getrandbits(32) for _ in range(16)]
    if tex:
        descs = []
        for _ in range(4):
            q = t.words([r.getrandbits(32), r.getrandbits(32)])
            descs.append(t.words([r.getrandbits(32), r.getrandbits(32), r.getrandbits(32), q]))
        entries = t.words([w for d in descs for w in (r.getrandbits(32), r.getrandbits(32), d)])
        words[10] = t.words([entries])
    t.poke32(NJ_PARAM, t.words(words))


def _buffers(t):
    r = t.rng
    t.poke32(NJ_BUF, t.words([t.buf(0x80), 0, t.buf(0x80), 0]))
    t.poke32(NJ_END, 0)
    t.poke32(NJ_FLAGS, r.choice((0, 0x400, 0x1000, 0x1400, 0x1, 0x200, 0x8000, r.getrandbits(32))))


def njSetkmCnkTextureNum(t):
    _param(t, tex=True)
    t.ret = 'r0'
    r = t.rng
    return [r.getrandbits(32), (r.getrandbits(32) & ~0x1FFF) | r.randrange(4)]


def njSetkmCnkBlendMode(t):
    _param(t)
    r = t.rng
    t.poke32(NJ_FLAGS, r.choice((0, 0x8000, r.getrandbits(32))))
    t.poke32(OVERRIDE, r.getrandbits(32))
    return [r.getrandbits(32)]


def _run(t):
    _param(t)
    _buffers(t)


def njStartVertexOpaque(t):
    _run(t)
    t.ret = 'r0'
    return []


def njStartVertexTrans(t):
    _run(t)
    t.ret = 'r0'
    return []


def _col(t):
    return t.words([t.rng.getrandbits(32) for _ in range(4)])


def njStartVertexIntensityOpaque(t):
    _run(t)
    t.ret = 'r0'
    return [_col(t)]


def njStartVertexIntensityOpaqueSpec(t):
    _run(t)
    t.ret = 'r0'
    return [_col(t), _col(t)]


def njStartVertexIntensityTrans(t):
    _run(t)
    t.ret = 'r0'
    return [_col(t)]


def njStartVertexIntensityTransSpec(t):
    _run(t)
    t.ret = 'r0'
    return [_col(t), _col(t)]


def njStartVertex(t):
    """modes of the plain runs: 0 to 15 and 32 to 47 (the intensity modes would read the colour at 0)"""
    k = _k('njStartVertex')
    _run(t)
    t.ret = 'r0'
    return [(0, 1, 2, 3, 8, 9, 10, 11, 32, 33, 34, 35, 40, 41, 15, 47, 4, 5, 6, 7, 12, 13, 14, 36, 44)[k]]


def njStartVertexIntensity(t):
    """every mode of the table, each once in 64 calls' worth of the first 25: the intensity ones twice as often"""
    k = _k('njStartVertexIntensity')
    _run(t)
    t.ret = 'r0'
    modes = (16, 17, 24, 25, 18, 19, 20, 21, 22, 23, 26, 27, 28, 29, 30, 31, 48, 49, 56, 57, 0, 8, 32, 40, 63)
    return [modes[k], _col(t), _col(t)]


def njStartVertexNonTexOpaqueIntens(t):
    """a plain opaque run with the colour c (four words): the header words 0 to 2 and the colour's words 4 to 7"""
    _run(t)
    t.ret = 'r0'
    return [_col(t)]


def njStartVertexNonTexTransIntens(t):
    """the plain translucent run (buffer 2) with the colour c"""
    _run(t)
    t.ret = 'r0'
    return [_col(t)]


def njStartVertexTexOpaqueIntens(t):
    """a textured opaque run with the colour c (the header's word 3 is the texture word)"""
    _run(t)
    t.ret = 'r0'
    return [_col(t)]


def njStartVertexTexTransIntens(t):
    """a textured translucent run (buffer 2) with the colour c"""
    _run(t)
    t.ret = 'r0'
    return [_col(t)]


def njStartVertexTexOpaqueIntensH(t):
    """the textured opaque run with the colour c and the specular s: a second block of c then s"""
    _run(t)
    t.ret = 'r0'
    return [_col(t), _col(t)]


def njStartVertexTexTransIntensH(t):
    """the textured translucent run (buffer 2) with the colour c and the specular s"""
    _run(t)
    t.ret = 'r0'
    return [_col(t), _col(t)]
