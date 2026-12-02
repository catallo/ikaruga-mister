"""tests for match/src/loader.c (tools/difftest.py; match/GUIDE.md says how they are written)"""
import struct

from model import _Calls

BANKS = 0x8C1E3C44             # BankL[16] (loader.h), 0x40 bytes each: name, state, done, entries, owner, models,
                               # nmodels, sprites, texlist, nsprites
BANK_BUSY, TEX_REQ_BUSY = 0x8C1E3C40, 0x8C175988
DISC_READ_START, DISC_READ_BUSY, DISC_READ_END = 0x8C07E798, 0x8C07E830, 0x8C07E858
DISC_READ_CANCEL, DISC_READ, DISC_DIR_SET = 0x8C07E890, 0x8C07E8D4, 0x8C07E9C8
NU_LOAD_TEXTURE, NU_LOAD_TEXTURE_REQ, NU_LOAD_TEXTURE_REQ_STOP = 0x8C06F196, 0x8C06F5F8, 0x8C06FDA4
NU_LOAD_TEXTURE_PVM = 0x8C06F47E
GD_FS_REMOUNT, NJ_RELEASE_TEXTURE, NJ_SET_TEXTURE_NAME = 0x8C023736, 0x8C05A5DC, 0x8C05AD30
FATAL, TASK_CREATE = 0x8C080754, 0x8C079314

# nuReadBinary's chunk tags: the file holds the name as text (big-endian word), the size little-endian (the SH-4 here
# runs little-endian; nuSwapCNK turns the tag's word round to the value compared)
TAGS = {'NJCM': 0x4E4A434D, 'NJTL': 0x4E4A544C, 'NMDM': 0x4E4D444D, 'NJBM': 0x4E4A424D, 'NJLI': 0x4E4A4C49,
        'NJCA': 0x4E4A4341, 'NJIN': 0x4E4A494E, 'NLIM': 0x4E4C494D, 'NCAM': 0x4E43414D, 'NSSM': 0x4E53534D}
END_WORD = 0xFFFFFFFF

UNREACHED = {
    'bank_load_model': "the exits of nuReadBinary's tag compare tree for a tag none of its own answers is: it only "
                        "gives back the tags the switch lists (and NCAM, which the switch has no case for), each "
                        "matched on its own leaf, so these 7 branches (14 instructions with their delay slots) cannot run",
    'bank_load_step': "the entry's kind is kind & 0xF, never negative, so the test for a negative kind after the "
                       "unsigned one (cmp/pz) is always passed",
}


_CALLS = {}


def _scenario(name, k):
    """the scenario of this call: the calls cycle through k scenarios in turn, so each one (a path the test must
    take: a read that fails, a task that is not made...) comes up in the 25 calls; the rest is chosen at random"""
    n = _CALLS.get(name, 0)
    _CALLS[name] = n + 1
    return n % k


class _Seq(_Calls):
    """_Calls, but each replaced callee gives back the next of a list of values the test chose (the last value
    again after them), so a retry gets the next answer. Its integer arguments (the first four, by sig) are
    noted in the log. A callee whose answers are all the same is a plain recorder."""

    def __init__(self, t):
        self.t = t
        self.cell = t.words([t.buf(0x1000)])

    def seq(self, addr, values, sig=''):
        vals = [v & 0xFFFFFFFF for v in values]
        vals += [vals[-1]] * 4
        qcell = self.t.words([self.t.words(vals)])
        code = [('lit', 1, self.cell), 0x6012]                  # mov.l log,r1; mov.l @r1,r0 (r0: log place)
        for ni, k in enumerate(sig.split('>')[0][:4]):
            if k != '-':
                code += [0x2002 | (4 + ni) << 4, 0x7004]        # mov.l r4+ni,@r0; add #4,r0
        code += [0x2102, ('lit', 1, qcell),                     # mov.l r0,@r1 (log place kept)
                 0x6012, 0x6202, 0x7004, 0x2102, 0x6023,        # the answer: *queue++ into r2, then r0
                 0x000B, 0x0009]                                # rts; nop
        if len(code) % 2:
            code.append(0x0009)
        lits, out = [], []
        for i, c in enumerate(code):
            if isinstance(c, tuple):
                at = len(code) * 2 + 4 * len(lits)
                lits.append(c[2])
                c = 0xD000 | c[1] << 8 | (at - ((2 * i + 4) & ~3)) // 4
            out.append(c)
        rec = self.t.bytes(struct.pack('<%dH' % len(out), *out) + struct.pack('<%dI' % len(lits), *lits))
        jump = struct.pack('<3H', 0xD001, 0x402B, 0x0009) + (b'\x09\x00' if addr % 4 == 0 else b'')
        for i, x in enumerate(jump + struct.pack('<I', rec)):
            self.t.poke8(addr + i, x)


def _stream(t, tags):
    """nuReadBinary's chunks: each its tag, its size (big-endian), its data; then a tag it does not know"""
    out = b''
    for tag in tags:
        if tag == 'NJTL':
            data = struct.pack('<II', t.u32(0, 0xFFFFFFFF), t.u32(0, 9))
        else:
            data = bytes(t.rng.randrange(256) for _ in range(4 * t.u32(2, 5)))
        out += struct.pack('>I', TAGS[tag]) + struct.pack('<I', len(data)) + data + bytes(4)   # 4: the reader looks
                                                                # there for a POF0 table, and moves past it
    return out + struct.pack('<II', 0, 0)


def _tags(t, need_tex):
    """the chunks of a file: each kind about half the time (the model's, its texture list is needed by the
    sprite and the step tests: need_tex), motions 0 to 3"""
    tags = [k for k in TAGS if k not in ('NJTL', 'NMDM') and t.u32(0, 1)]
    if need_tex or t.u32(0, 2):
        tags.append('NJTL')
    tags += ['NMDM'] * t.u32(0, 3)
    t.rng.shuffle(tags)
    return tags


def _work(t, async_, entry=0, model=0, sprite=0, texname=0, sub=0, step=0, bank=0, gindex=0, texnum=0):
    """a BankLoad (loader.h): async, step, sub, bank, entry, model, sprite, texname, gindex, texnum, msg"""
    b = bytearray(0x40)
    struct.pack_into('<BBBBIIIIIII', b, 0, async_, step, sub, 0, bank, entry, model, sprite, texname, gindex,
                     texnum)
    return t.bytes(bytes(b))


def _table(t, family, pvm_ok=True):
    """a table of LoadEntry (kind, unk, name, name2) ending in LOAD_END. family bits: 1 model files (LOAD_MODEL and
    LOAD_MODEL2, with or without a PVM), 2 sprite sets (LOAD_SPRITES, LOAD_SPRITESN with 0 to 2 more textures, and
    a set with no file), 4 a directory first, 8 an entry of a kind no entry has (6: the switch's default), and
    sometimes (one time in five) that one too. Returns (address, models, sets, textures)."""
    name = t.bytes(b'SYS.BIN\0')
    pvm = t.bytes(b'TEX.PVM\0')
    words, nm, ns, ntex = [], 0, 0, 0
    if family & 4:
        words += [END_WORD, 4, t.u32(0, 9), 0]
    if family & 1:
        for _ in range(t.u32(1, 3)):
            words += [END_WORD, t.rng.choice((0, 1)), name, t.rng.choice((0, pvm)) if pvm_ok else 0]
            nm += 1
    if family & 2:
        for _ in range(t.u32(1, 3)):
            kind = t.rng.choice((2, 3))
            if kind == 3:
                count, first = t.u32(0, 2), t.u32(0, 3)
                kind |= count << 16 | first << 24
                ntex += count
            else:
                ntex += 1
            words += [END_WORD, kind, t.rng.choice((0, name)), pvm]
            ns += 1
    if family & 8 or t.u32(0, 4) == 0:
        words += [END_WORD, 6, 0, 0]
    words += [END_WORD, 5, 0, 0]
    return t.words(words), nm, ns, ntex


def _areas(t, nm, ns, ntex):
    """the arrays a bank's loading fills: its models (0x14 each), sprite sets (8), texture names (12)"""
    return (t.bytes(bytes(0x14 * (nm + 1))), t.bytes(bytes(8 * (ns + 1))), t.buf(12 * (ntex + 1)))


def _text(t, addr, s):
    for i, b in enumerate(s):
        t.poke8(addr + i, b)


def _fill(t, bank, name=b'', state=-1, owner=0, models=0, nmodels=0, sprites=0, nsprites=0):
    a = BANKS + 0x40 * bank
    _text(t, a, bytes(name) + b'\0' * (0x20 - len(name)))
    t.poke8(a + 0x20, state & 0xFF)
    t.poke32(a + 0x24, owner)
    t.poke32(a + 0x28, models)
    t.poke32(a + 0x2C, nmodels)
    t.poke32(a + 0x30, sprites)
    t.poke32(a + 0x3C, nsprites)


def bank_load_model(t):
    # the model's file: read at once (scenarios 0-2, 9, 12) or in the background (3-8, 10, 11, 13-16), with a
    # texture list (none in 0 sometimes: the routine stops there), a PVM or not. Each scenario is one way out (a
    # failed read, a texture load that fails, a state begun later), and the 25 calls cover all of them
    s = _scenario('bank_load_model', 24)
    sub = {11: 1, 13: 2, 14: 3, 15: 4, 16: 7, 17: 5, 18: 6, 19: 5, 20: 6, 22: 8, 23: 6}.get(s, 0)   # the state begun in
    need_tex = s != 0 or t.u32(0, 1) == 1
    if s == 9:
        tags = list(TAGS)                   # every kind of chunk, once
        t.rng.shuffle(tags)
    elif s == 0 and t.u32(0, 1) == 0:
        tags = []                           # a file with no chunks: no texture list
    else:
        tags = _tags(t, need_tex)
    good = t.bytes(_stream(t, tags))
    pvm = s in (6, 12, 21) or (s == 0 and t.u32(0, 1) == 1) or sub in (5, 6, 7) or s == 14
    c = _Seq(t)
    c.seq(DISC_READ_START, {6: [0, END_WORD], 3: [END_WORD], 8: [1], 19: [1]}.get(s, [0]), 'p')
    c.seq(DISC_READ_BUSY, [END_WORD] if s in (4, 20) else ([1] if s in (11, 13, 23) else [0]), 'p')
    c.seq(DISC_READ_END, [good])
    c.seq(DISC_READ, [0] if s == 1 else ([good, 0] if s == 12 else [good, good]), 'pp')
    c.seq(NU_LOAD_TEXTURE, [END_WORD] if s == 2 else [0], 'p')
    c.seq(NU_LOAD_TEXTURE_REQ, {5: [END_WORD], 10: [1], 7: [0], 15: [2]}.get(s, [0]), 'p')
    c.seq(NU_LOAD_TEXTURE_PVM, [END_WORD] if s == 21 or (s == 0 and t.u32(0, 1)) else [0], 'pp')
    c.seq(FATAL, [0], '-')
    name = t.rng.choice((b'SYS.BIN', b'MODEL2.BIN'))
    entry = t.words([END_WORD, 0, t.bytes(name + b'\0'), t.bytes(b'TEX.PVM\0') if pvm else 0])
    tl = t.words([t.buf(8), 2])
    m = t.words([tl if sub in (4, 5, 6, 7, 8) else 0, 0, 0, 0, 0])
    w = _work(t, 1 if s >= 3 and s not in (9, 12, 21) else 0, entry=entry, model=m, sub=sub)
    t.ret = 'r0'
    return [w]


def bank_load_sprite(t):
    # a sprite set's file: its entry with no file (scenario 1: data 0), or read at once (0) or in the background
    # (2-6), with the read's answer; 4 is the switch's default, 7 begins in a later state
    s = _scenario('bank_load_sprite', 8)
    buf = t.words([t.u32(0, 9), t.u32(0, 0xFFFF)])
    c = _Seq(t)
    c.seq(DISC_READ_START, [END_WORD] if s == 2 else ([1] if s == 5 else [0]), 'p')
    c.seq(DISC_READ_BUSY, [END_WORD] if s == 3 else ([1] if s == 4 else [0]), 'p')
    c.seq(DISC_READ_END, [buf])
    c.seq(DISC_READ, [buf], 'pp')
    sub = 4 if s == 6 else (t.rng.choice((1, 2)) if s == 7 else 0)
    name = 0 if s == 1 else t.bytes(b'SPR.BIN\0')
    entry = t.words([END_WORD, 2, name, 0])
    sprite = t.words([0, 0])
    w = _work(t, 1 if s >= 2 else 0, entry=entry, sprite=sprite, sub=sub, texnum=t.u32(0, 0xFFFF))
    t.ret = 'r0'
    return [w]


def bank_load_cancel(t):
    # mode_start: a read in progress, or a texture request, is given up; the flags cleared
    c = _Seq(t)
    c.seq(DISC_READ_CANCEL, [0])
    c.seq(NU_LOAD_TEXTURE_REQ_STOP, [0])
    c.seq(GD_FS_REMOUNT, [0])
    t.poke8(BANK_BUSY, t.u32(0, 1))
    t.poke8(TEX_REQ_BUSY, t.u32(0, 1))
    return []


def bank_load_step(t):
    # the entries of a bank's table, from its step (0; 1-3 the later steps, 2 the sprite textures), in the background
    # or at once, with the bank's loading flags and callback as the scenario has them (each way out, and a kind of
    # entry no table has)
    s = _scenario('bank_load_step', 11)
    family = {0: 1, 1: 2, 2: 6, 3: 1, 4: 3, 5: 9, 6: 2, 7: 7, 8: 6, 9: 1, 10: 1}[s]
    bank = t.u32(0, 15)
    table, nm, ns, ntex = _table(t, family, pvm_ok=s != 7)   # 7 counts its models' texture requests: no PVM
    models, sprites, texnames = _areas(t, nm, ns, ntex)
    good = t.bytes(_stream(t, ['NJCM', 'NJTL', 'NMDM']))
    c = _Seq(t)
    cb = c.recorder('', 0)
    c.seq(DISC_READ_START, [0], 'p')
    c.seq(DISC_READ_BUSY, [1] if s == 10 else [0], 'p')      # 10: a model still loading: the step waits
    c.seq(DISC_READ_END, [good])
    c.seq(DISC_READ, [good], 'pp')
    c.seq(NU_LOAD_TEXTURE, [0], 'p')
    # 7: each model's own texture request gets 1 (done), then the sprite textures' gets -1
    c.seq(NU_LOAD_TEXTURE_REQ, {6: [1], 7: [1] * nm + [END_WORD], 8: [2]}.get(s, [0]), 'p')
    c.seq(NU_LOAD_TEXTURE_PVM, [0], 'pp')
    c.seq(NJ_SET_TEXTURE_NAME, [0], 'ppii')
    c.seq(DISC_DIR_SET, [0], 'i')
    c.seq(FATAL, [0], '-')
    t.poke8(BANK_BUSY, 1 if s == 3 else 0)
    t.poke8(TEX_REQ_BUSY, t.u32(0, 1))
    _fill(t, bank, nsprites=ns, owner=cb if s == 4 else 0, sprites=sprites, nmodels=nm, models=models)
    step = {1: 1, 2: 2, 4: 1, 6: 2, 8: 2, 9: 3}.get(s, 0)
    w = _work(t, 1 if s in (2, 6, 7, 8, 10) else 0, entry=table, model=models, sprite=sprites, texname=texnames,
              step=step, bank=bank, gindex=bank << 8)
    t.ret = 'r0'
    return [w]


def bank_load(t):
    # a bank's table loaded: nothing if the bank has that name (0); else its old contents freed, its lists made,
    # and the entries read at once (with a callback, or not) or as a task; the scenario says which
    s = _scenario('bank_load', 8)
    bank = t.u32(0, 15)
    name = t.rng.choice((b'SYS.BIN', b'MODEL2.BIN'))
    family = {3: 3, 4: 7, 5: 3, 6: 3, 7: 1}.get(s, 1)
    table, nm, ns, ntex = _table(t, family)
    good = t.bytes(_stream(t, ['NJCM', 'NJTL', 'NMDM']))
    c = _Seq(t)
    cb = c.recorder('', 0)
    fresh = t.buf(0x40)
    c.seq(TASK_CREATE, [0] if s == 6 else [fresh], 'ppii')
    c.seq(DISC_READ_START, [0], 'p')
    c.seq(DISC_READ_BUSY, [0], 'p')
    c.seq(DISC_READ_END, [good])
    c.seq(DISC_READ, [0, good] if s == 4 else [good, good], 'pp')
    c.seq(NU_LOAD_TEXTURE, [END_WORD, 0] if s == 7 else [0, 0], 'p')
    c.seq(NU_LOAD_TEXTURE_REQ, [0], 'p')
    c.seq(NU_LOAD_TEXTURE_PVM, [0], 'pp')
    c.seq(NJ_SET_TEXTURE_NAME, [0], 'ppii')
    c.seq(DISC_DIR_SET, [0], 'i')
    c.seq(FATAL, [0], '-')
    c.seq(NJ_RELEASE_TEXTURE, [0], 'p')
    t.poke8(BANK_BUSY, 0)
    t.poke8(TEX_REQ_BUSY, 0)
    state = {0: 0, 1: 0, 2: 1}.get(s, -1)
    old = name if s == 0 else b'OLD.BIN'
    _fill(t, bank, name=old, state=state, owner=0, models=0, nmodels=0, sprites=0, nsprites=0)
    n = t.bytes(name + b'\0')
    t.ret = 'r0'
    return [n, bank, table, 1 if s in (5, 6) else 0, cb if s == 4 else 0]
