"""tests for match/src/model.c (tools/difftest.py; match/GUIDE.md says how they are written)"""
import os
import re
import struct

from common import ARENA

BANKS = 0x8C1E3C44              # 0x40 bytes a bank: +0x28 its models (0x14 bytes each)
FOG_ON, FOG_KIND = 0x8C175418, 0x8C175414
NODE_COUNT, NODE_INDEX = 0x8C175160, 0x8C175164

SIGS = {'njFogEnable': '', 'njFadeEnable': '', 'njFadeDisable': ''}

# (flags >> 24) & 3 is at most 3, and the game compares it with 0x03000000 (3 << 24): never equal, so the
# game's 0x8000 control bit (model_begin's line 113 of model.c) is never set. 8C07AA8C-8C07AA92 cannot run.
UNREACHED = {'model_begin': 'the game compares (flags >> 24) & 3, at most 3, with 0x03000000: never true'}


def _plist(t, with_strips):
    """a chunk model's polygon list: small chunks (two words), sized ones, maybe a strip chunk 0x41, the end"""
    w = []
    for _ in range(t.u32(0, 5)):
        k = t.u32(0, 2)
        if k == 0:
            w += [t.u32(0, 15) | t.u32(0, 255) << 8, t.u32(0, 0xFFFF)]
        else:
            size = t.u32(0, 6)
            kind = t.rng.choice((0x10, 0x13, 0x40, 0x42, 0x4B, 0xFF)) if k == 1 else 0x40
            w += [kind | t.u32(1, 255) << 8, size] + [t.u32(0, 0xFFFF) for _ in range(size)]
    if with_strips:
        w += [0x41 | t.u32(0, 255) << 8, 8, t.u32(0, 0xFFFF)] + [t.u32(0, 0xFFFF) for _ in range(7)]
    w += [0xFF, 0x41, 3, 4]
    return t.bytes(struct.pack('<%dH' % len(w), *w))


def _object(t, model=None, child=0, sibling=0, flags=0):
    """an NJS_CNK_OBJECT (0x38 bytes)"""
    if model is None:
        model = t.buf(0x18)
    return t.bytes(struct.pack('<II', flags, model) + bytes(t.rng.randrange(256) for _ in range(0x24)) +
                   struct.pack('<III', child, sibling, 0))


def cnk_strips_open(t):
    model = t.words([t.buf(16), _plist(t, t.u32(0, 3) != 0), 0, 0, 0, 0])
    t.ret = 'r0'
    return [_object(t, model)]


def cnk_strips_scroll(t):
    n = t.u32(0, 5)
    w = []
    for _ in range(n):
        k = t.u32(0, 6)
        w.append(k if t.u32(0, 1) else (-k & 0xFFFF))
        w += [t.u32(0, 0xFFFF) for _ in range(3 * k)]
    w += [t.u32(0, 0xFFFF) for _ in range(8)]
    return [t.words([n, t.bytes(struct.pack('<%dH' % len(w), *w))]), t.u32(0, 0xFFFF), t.u32(0, 0xFFFF)]


def _flags(t):
    f = t.rng.getrandbits(32)
    for bit in (0x80000000, 0x40000000, 0x20000000, 0x10000000, 0x08000000, 0x8000, 0x4000):
        if t.u32(0, 1):
            f &= ~bit
    return f & ~0xC | t.u32(0, 1) * 0x03000000


def draw_fog(t):
    t.shallow = True
    t.poke8(FOG_ON, t.rng.choice((0, 1, 1, 1)))
    t.poke8(FOG_KIND, t.rng.choice((0, 0, 1, 1, 2)))
    return [_flags(t)]


class _Calls:
    """Callees replaced by recorders, for routines whose path depends on what a callee returns (a shallow
    test's made-up result for the first call is always 3) or gives back through a pointer, or whose arguments
    point at things that change later. A recorder is a few instructions in the test's memory that write a tag
    and the callee's arguments (and what they point at, if asked) to a log there, fill in what the callee
    would, and return a chosen value. The callee's first instructions are set to jump to it (or a table's
    entry to point at it), the same in both runs. So the test stays deep, and the log, being memory, is
    compared, with the place it has reached."""

    def __init__(self, t):
        self.t = t
        log = t.buf(0x600)
        self.cell = t.words([log])

    def recorder(self, sig='', ret=0, tag=0, mem=(), put=(), junk=False):
        """sig as in SIGS (the arguments to note, '-' for one to pass over). ret: the value returned.
        mem: (argument, words, offset, step) lists of words to note from where an argument points.
        put: (argument, [words]) lists of words to write where an argument points. Returns its address."""
        code = []
        if junk and ret > 0x7F:
            # the sweep (DIFFTEST_JUNK, tools/difftest.py), for task_create: the work it returns (r6 bytes) is filled
            # with junk as it is called, the same in both runs, whatever the test laid there: a field the game's
            # make sets to 0 and ours leaves shows
            code += [('lit', 3, ret), 0x6263,                   # mov.l ret,r3; mov r6,r2
                     0x6123, 0x4108, 0x312C, 0x715B,            # mov r2,r1; shll2 r1; add r2,r1; add #0x5B,r1
                     0x2310, 0x7301, 0x4210, 0x8BF8]            # mov.b r1,@r3; add #1,r3; dt r2; bf (the loop)
        code += [('lit', 1, self.cell), 0x6012,                 # mov.l cell,r1; mov.l @r1,r0
                 0xE200 | tag & 0x7F, 0x2022, 0x7004]           # mov #tag,r2; mov.l r2,@r0; add #4,r0
        ni = nf = 0
        for k in re.findall(r'b\d+|[ipfch-]', sig.split('>')[0]):
            if k[0] == 'b':                                     # a pointer to that many bytes: what it points to
                code += [0x6303 | (4 + ni) << 4] if ni < 4 else [0x53F0 | (ni - 4)]     # into r3
                n = int(k[1:])
                code += [0x6236, 0x2022, 0x7004] * (n // 4)     # mov.l @r3+,r2; mov.l r2,@r0; add #4,r0
                code += [0x6234, 0x622C, 0x2022, 0x7004] * (n % 4)   # the odd bytes: mov.b @r3+,r2; extu.b
                ni += 1
                continue
            if k == 'f':
                code += [0xF00A | (4 + nf) << 4, 0x7004]        # fmov.s fr4+nf,@r0; add #4,r0
                nf += 1
            elif k == '-':                                      # an integer argument not to note (a stack address)
                ni += 1
            else:
                # the argument into r2: r4-r7 for the first four, then the caller's stack words (@(0,r15) ...;
                # the recorder is jumped to, so r15 is still the caller's): mov r4+ni,r2 or mov.l @(4(ni-4),r15),r2
                code += [0x6203 | (4 + ni) << 4] if ni < 4 else [0x52F0 | (ni - 4)]
                if k in 'ch':                                   # a byte or halfword argument: its low bits only
                    code += [0x622C if k == 'c' else 0x622D]    # extu.b/w r2,r2
                code += [0x2022, 0x7004]                        # mov.l r2,@r0; add #4,r0
                ni += 1
        for arg, words, off, step, *size in mem:
            # size 'b': bytes, not words (a byte field whose neighbours are the caller's leftovers)
            code += [0x6303 | (4 + arg) << 4]                   # mov r4+arg,r3
            if off:
                code += [0x7300 | off]                          # add #off,r3
            for _ in range(words):
                load = [0x6230, 0x622C] if size == ['b'] else [0x6232]   # mov.b @r3,r2; extu.b r2,r2 / mov.l @r3,r2
                code += load + [0x2022, 0x7004, 0x7300 | step]      # mov.l r2,@r0; add #4,r0; add #step,r3
        for arg, words in put:
            for k, w in enumerate(words):
                code += [('lit', 2, w), 0x1020 | (4 + arg) << 8 | k]    # mov.l w,r2; mov.l r2,@(4k,r4+arg)
        code += [0x2102]                                        # mov.l r0,@r1
        if ret > 0x7F:
            code += [('lit', 0, ret), 0x000B, 0x0009]           # mov.l ret,r0; rts; nop
        else:
            code += [0x000B, 0xE000 | ret]                      # rts; mov #ret,r0
        if len(code) % 2:
            code.append(0x0009)
        lits, out = [], []
        for i, c in enumerate(code):
            if isinstance(c, tuple):
                at = len(code) * 2 + 4 * len(lits)
                lits.append(c[2])
                c = 0xD000 | c[1] << 8 | (at - ((2 * i + 4) & ~3)) // 4
            out.append(c)
        return self.t.bytes(struct.pack('<%dH' % len(out), *out) + struct.pack('<%dI' % len(lits), *lits))

    def replace(self, addr, sig='', ret=0, tag=0, mem=(), put=()):
        """the routine at addr becomes a jump to a recorder"""
        rec = self.recorder(sig, ret, tag, mem, put, junk=addr == 0x8C079314 and bool(os.environ.get('DIFFTEST_JUNK')))
        jump = struct.pack('<3H', 0xD001, 0x402B, 0x0009) + (b'\x09\x00' if addr % 4 == 0 else b'')
        for i, x in enumerate(jump + struct.pack('<I', rec)):   # mov.l @(4,pc),r0; jmp @r0; nop; the address
            self.t.poke8(addr + i, x)

    def table(self, addr, n, sig):
        """n routine addresses at addr: each becomes its own recorder (tag: its index + 1)"""
        for i in range(n):
            self.t.poke32(addr + 4 * i, self.recorder(sig, i, i + 1))


MODEL_BEGIN, NODES_WALK, NODES_WALK_MOTION, START_MOTION = 0x8C07A9FC, 0x8C07ACE4, 0x8C07ADF4, 0x8C059ACC
DRAW_OBJECT, DRAW_MODEL, DRAW_MOTION = 0x8C0DDA1C, 0x8C0DDA2C, 0x8C0DDA3C
NJ_CNK_MODEL_CLIP, NJ_SET_TEXTURE, DRAW_FOG, LIGHT_POINT_OFF = 0x8C0416CC, 0x8C05D06E, 0x8C07A984, 0x8C07D26C
MATERIAL_A = 0x8C0DD9A0             # draw_material_a, then draw_material_b


def model_begin(t):
    # njCnkModelClip says in or out; njSetConstantAttr, njSetConstantMaterial and njControl3D are run (they
    # only store what they are given)
    c = _Calls(t)
    c.replace(NJ_CNK_MODEL_CLIP, 'p', t.u32(0, 1), 1)
    c.replace(NJ_SET_TEXTURE, 'p', 1, 2)
    c.replace(DRAW_FOG, 'i', 0, 3)
    c.replace(LIGHT_POINT_OFF, 'i', 0, 4)
    for i in range(8):
        t.pokef(MATERIAL_A + 4 * i, t.rng.random())
    t.ret = 'r0'
    return [_flags(t), t.buf(8), _object(t)]


def _bank(t, with_motions=False):
    """a bank with a few models; returns the id of one of them (bank << 16 | model)"""
    bank, n = t.u32(0, 15), t.u32(1, 6)
    k = t.u32(0, n - 1)
    rows = b''
    for _ in range(n):
        motions = t.words([t.buf(16) for _ in range(4)]) if with_motions else 0
        rows += struct.pack('<5I', t.buf(8), t.buf(8), _object(t), t.rng.getrandbits(32), motions)
    t.poke32(BANKS + 0x40 * bank + 0x28, t.bytes(rows))
    return bank << 16 | k


def _begin(t):
    """model_begin replaced: it returns 0 two times in three; returns the recorders' maker"""
    c = _Calls(t)
    c.replace(MODEL_BEGIN, 'ipp', t.rng.choice((0, 0, 0x3F)), 0x40)
    return c


def model_draw(t):
    c = _begin(t)
    c.table(DRAW_OBJECT, 16, 'p')
    t.ret = 'r0'
    return [t.rng.getrandbits(32), _bank(t)]


def _tree(t, depth=0):
    """a tree of objects: returns (the first object, how many)"""
    first, count, prev = 0, 0, 0
    for _ in range(t.u32(1, 3)):
        child, c = _tree(t, depth + 1) if depth < 3 and t.u32(0, 2) == 0 else (0, 0)
        o = _object(t, t.rng.choice((0, 1)) and t.buf(0x18), child, 0, t.rng.choice((0, 0, 8)))
        if prev:
            struct.pack_into('<I', t.mem, prev - ARENA + 0x30, o)
        else:
            first = o
        prev, count = o, count + 1 + c
    return first, count


def model_nodes_count(t):
    t.poke8(NODE_COUNT, t.u32(0, 20))
    return [_tree(t)[0]]


def model_nodes_build(t):
    first, count = _tree(t)
    start = t.u32(0, 3)
    t.poke8(NODE_INDEX, start)
    return [t.buf(0x14 * (count + start + 1)), first]


def model_nodes_open(t):
    first, _ = _tree(t)
    bank, k = t.u32(0, 15), t.u32(0, 5)
    t.poke32(BANKS + 0x40 * bank + 0x28, t.bytes(bytes(0x14 * k) + struct.pack('<5I', 0, 0, first, 0, 0)))
    t.poke8(NODE_COUNT, t.u32(0, 255))
    t.poke8(NODE_INDEX, t.u32(0, 255))
    t.ret = 'r0'
    return [bank << 16 | k]


def model_draw_nodes(t):
    c = _begin(t)
    c.replace(NODES_WALK, 'ppp', 0, 0x41)
    t.ret = 'r0'
    return [t.rng.getrandbits(32), _bank(t), t.buf(0x14), t.buf(16)]


def model_draw_nodes_motion(t):
    c = _begin(t)
    c.replace(START_MOTION, 'pf', 0, 0x42)
    c.replace(NODES_WALK_MOTION, 'ppp', 0, 0x43)
    t.ret = 'r0'
    return [t.f(0.0, 60.0), t.rng.getrandbits(32), _bank(t, True), t.buf(0x14), t.buf(16), t.u32(0, 3)]


def model_draw_motion(t):
    c = _begin(t)
    c.table(DRAW_MOTION, 16, 'ppf')
    t.ret = 'r0'
    return [t.f(0.0, 60.0), t.rng.getrandbits(32), _bank(t, True), t.u32(0, 3)]
