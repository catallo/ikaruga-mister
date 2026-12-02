"""tests for match/src/nj_cnk_object.c (tools/difftest.py; match/GUIDE.md says how they are written).

njCnkTransformObject is given a tree of 1 to 3 siblings, each with 0 to 2 children (to depth 2), with evaluation flags that
are random sets of the bits it reads (the three that skip the matrix work all set a third of the time); the XMTRX and the
matrix stack are nj_matrix's (the matrix routines it calls run deep, in both). The model draw routine is a recorder
that logs the model and the XMTRX at the time of the draw (the matrix is popped after the draw, so without this the
translate, rotate and scale steps leave no trace in the memory the test compares) and returns 0 or 1 for the whole call. njCnkSetRotate loads a random matrix into the XMTRX. The two
DrawObject routines hand the tree to the Easy and the Easy multi-light draw: those are recorders too."""
import struct

from model import _Calls
from nj_matrix import _xmtrx, _stack

MATRIX_BUF = 0x8C11EAC8
EASY_DRAW, EASY_MULTI_DRAW = 0x8C041CD2, 0x8C042332
COUNTS = {}
BITS = (0x20, 0x100, 0x400, 0x800, 0x1000)


def _calls(t):
    """the recorders' maker, with a log big enough for every draw of the tree (each logs 72 bytes)"""
    c = _Calls(t)
    c.cell = t.words([t.buf(0x4000)])
    return c


def _xrecorder(c, ret, tag):
    """a draw routine that logs a tag, its argument (the model) and the XMTRX (16 words: the XF registers, read through
    frchg and stored by fmov.s fr15..fr0 at pre-decrement) and returns ret"""
    code = [('lit', 1, c.cell), 0x6012,                     # mov.l cell,r1; mov.l @r1,r0
            0xE200 | tag & 0x7F, 0x2022, 0x7004,            # mov #tag,r2; mov.l r2,@r0; add #4,r0
            0x2042, 0x7004,                                  # mov.l r4,@r0; add #4,r0
            0xFBFD, 0x7040]                                  # frchg; add #64,r0
    code += [0xF00B | m << 4 for m in range(15, -1, -1)]    # fmov.s fr15,@-r0 ... fmov.s fr0,@-r0
    code += [0x7040, 0xFBFD, 0x2102, 0x000B, 0xE000 | ret]  # add #64,r0; frchg; mov.l r0,@r1; rts; mov #ret,r0
    if len(code) % 2:
        code.insert(-2, 0x0009)
    lits, out = [], []
    for i, w in enumerate(code):
        if isinstance(w, tuple):
            at = len(code) * 2 + 4 * len(lits)
            lits.append(w[2])
            w = 0xD000 | w[1] << 8 | (at - ((2 * i + 4) & ~3)) // 4
        out.append(w)
    return c.t.bytes(struct.pack('<%dH' % len(out), *out) + struct.pack('<%dI' % len(lits), *lits))


def _xreplace(c, addr, ret, tag):
    """the routine at addr becomes a jump to an _xrecorder"""
    rec = _xrecorder(c, ret, tag)
    jump = struct.pack('<3H', 0xD001, 0x402B, 0x0009) + (b'\x09\x00' if addr % 4 == 0 else b'')
    for i, x in enumerate(jump + struct.pack('<I', rec)):
        c.t.poke8(addr + i, x)


def _flags(r, k):
    """the low three bits (no translation, no rotation, no scale) run through all eight values over the objects, the rest
    random: bit 3 (no model) a fifth of the time, bit 4 (no children) a third, and always on an object with no child, the others (0x20, 0x100, 0x400, 0x800, 0x1000)
    each four times in ten"""
    COUNTS['obj'] = COUNTS.get('obj', 0) + 1
    f = (COUNTS['obj'] + k) % 8
    f |= r.choice((0, 0, 0, 0, 8))
    f |= r.choice((0, 0x10, 0))
    for b in BITS:
        if r.random() < 0.4:
            f |= b
    return f


def _tree(t, k, depth=0, force=False):
    """a chain of siblings; returns the first object's address"""
    r = t.rng
    n = r.randrange(1, 4)
    objs = []
    for _ in range(n):
        child = _tree(t, k + 1, depth + 1) if depth < 2 and r.random() < 0.5 else 0
        fl = _flags(r, k + len(objs))
        if force and depth == 0 and not objs:       # the first object takes no matrix, draws, and walks its child whatever draw returns
            child = child or _tree(t, k + 1, depth + 1)
            fl = fl & ~(7 | 8 | 0x10 | 0x100) | 7
        if child == 0:                   # the game walks a null child (and faults at address 0) unless bit 4 says there is none
            fl |= 0x10
        objs.append([fl, t.buf(8), child, 0])
    addrs = []
    for fl, model, child, sib in reversed(objs):
        sib = addrs[-1] if addrs else 0
        data = struct.pack('<II3f3i3fII f', fl, model, r.uniform(-9, 9), r.uniform(-9, 9), r.uniform(-9, 9),
                           r.randrange(-70000, 70000), r.randrange(-70000, 70000), r.randrange(-70000, 70000),
                           r.uniform(0.2, 3), r.uniform(0.2, 3), r.uniform(0.2, 3), child, sib, r.uniform(-1, 1))
        addrs.append(t.bytes(data))
    return addrs[-1]


def njCnkTransformObject(t):
    k = COUNTS.get('tr', 0)
    COUNTS['tr'] = k + 1
    k %= 25
    _xmtrx(t)
    base, top, limit = _stack(t)
    if k % 4 == 1:                       # the stack full: a push does not go through
        t.poke32(0x8CDE0000 + 0x184, limit)
    c = _calls(t)
    draw = _xrecorder(c, t.rng.choice((0, 1)), 5)
    t.poke32(MATRIX_BUF, t.words([t.rng.getrandbits(32) & 0x3FFFFFFF for _ in range(16)]))
    return [_tree(t, k, 0, k % 3 == 1), draw]


def njCnkSetRotate(t):
    _xmtrx(t)
    return [t.words([t.rng.getrandbits(32) & 0x3FFFFFFF for _ in range(16)])]


def njCnkEasyDrawObject(t):
    k = COUNTS.get('e', 0)
    COUNTS['e'] = k + 1
    _xmtrx(t)
    _stack(t)
    c = _calls(t)
    _xreplace(c, EASY_DRAW, t.rng.choice((0, 1)), 6)
    return [_tree(t, k)]


def njCnkEasyMultiDrawObject(t):
    k = COUNTS.get('m', 0)
    COUNTS['m'] = k + 1
    _xmtrx(t)
    _stack(t)
    c = _calls(t)
    _xreplace(c, EASY_MULTI_DRAW, t.rng.choice((0, 1)), 7)
    return [_tree(t, k)]
