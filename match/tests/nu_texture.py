"""tests for match/src/nu_texture.c (tools/difftest.py; match/GUIDE.md says how they are written).

The Njutil loaders call the texture manager, the file system and the palette setters: those are replaced by
recorders (model.py's _Calls) that log their arguments and give back what the test chooses, so the routines run
deep in their own code, the same in both runs."""
import struct

from common import ARENA
from model import _Calls

WORK_BASE, WORK_POS = 0x8C13B250, 0x8C13B254
NJ = {                                           # the SDK's, as names_sdk.tsv gives them
    'njInitTextureErrStat': 0x8C05D148, 'njCheckAttrGlobalIndex': 0x8C03CD00, 'njCheckFileName': 0x8C05C1E0,
    'gdFsOpen': 0x8C0237D8, 'gdFsGetFileSctSize': 0x8C022F32, 'nuGetTextureBuffer': 0x8C06EC74,
    'gdFsRead': 0x8C02300A, 'gdFsClose': 0x8C022EE0, 'gdFsGetStat': 0x8C023490, 'gdFsGetErrStat': 0x8C0235EC,
    'njLoadPvrHeader': 0x8C05C6A8, 'njEntryTextureManageNum': 0x8C05CFA6,
    'njLoadTexturePartManageNum': 0x8C05CEF0, 'njReleaseTextureManageNum': 0x8C05CF8C,
    'njLoadTextureManageNum': 0x8C05CF36, 'njLoadTextureFinishDMA': 0x8C05C894,
    'njSearchTextureManageNum': 0x8C05CD16, 'njGetTexManageNum': 0x8C05C344, 'njLinkTexlist': 0x8C05CEC2,
    'njGetCurrentTexList': 0x8C05D078, 'njSetPaletteBank': 0x8C05A05C, 'njSetPaletteMode': 0x8C05A12C,
    'njSetPaletteData': 0x8C05A19E, 'syMemCopy': 0x8C029DAC,
}
TYPES = (0, 0x40000000, 0x8000000, 0x4000000, 0x10000000, 0x1C000000)
TRVP, HMVP, LPVP = 0x54525650, 0x484D5650, 0x4C505650
MDLN, CONV, PVMI, IMGC, COMM = 0x4E4C444D, 0x564E4F43, 0x494D5650, 0x43474D49, 0x4D4D4F43


def _u(v):
    return v & 0xFFFFFFFF


def _attr(t):
    return t.rng.choice(TYPES) | t.u32(0, 0x3FFFFF)


def _texlist(t, n):
    """an NJS_TEXLIST (textures, nbTexture) over n NJS_TEXNAMEs (filename, attr, texaddr); returns its address"""
    words = []
    for _ in range(max(n, 1)):
        words += [t.buf(0x20), _attr(t), t.u32(0, 0xFFFFFFFF)]
    return t.words([t.words(words), n])


import re


def _rec(c, addr, sig, ret, tag, put=(), put_stack=()):
    """a recorder at the callee addr (model.py's _Calls.recorder, which cannot write a stack argument: put_stack
    is (index, words): the words written where the stack argument (index 0 = the 5th) points). The sig letters
    as in SIGS; '-' is an argument not noted (a pointer into the routine's own frame, whose place differs)."""
    code = [('lit', 1, c.cell), 0x6012, 0xE200 | tag & 0x7F, 0x2022, 0x7004]
    ni = 0
    for k in re.findall(r'b\d+|[ipfch-]', sig.split('>')[0]):
        if k == '-':
            ni += 1
            continue
        if k[0] == 'b':
            code += [0x6303 | (4 + ni) << 4] if ni < 4 else [0x53F0 | (ni - 4)]
            n = int(k[1:])
            code += [0x6236, 0x2022, 0x7004] * (n // 4) + [0x6234, 0x622C, 0x2022, 0x7004] * (n % 4)
        else:
            code += [0x6203 | (4 + ni) << 4] if ni < 4 else [0x52F0 | (ni - 4)]
            code += [0x2022, 0x7004]
        ni += 1
    for arg, words in put:
        for k, w in enumerate(words):
            code += [('lit', 2, _u(w)), 0x1020 | (4 + arg) << 8 | k]
    for index, words in put_stack:
        code += [0x53F0 | index]                         # mov.l @(4*index,r15),r3
        for k, w in enumerate(words):
            code += [('lit', 2, _u(w)), 0x1320 | k]      # mov.l r2,@(4k,r3)
    code += [0x2102]
    if isinstance(ret, (list, tuple)):      # a sequence: the 1st, 2nd, 3rd... call gives ret[0], ret[1]...
        cc = c.t.words([0])                 # (the count of calls so far, then 4 values, the last repeated)
        tbl = c.t.words([_u(x) for x in (list(ret) + [ret[-1]] * 4)[:4]])
        code += [('lit', 1, cc), 0x6212, 0x6323, 0x7301, 0x2132,     # r2 = count; count + 1 stored
                 0xE003, 0x2209, 0x4208,                            # r2 = (count & 3) * 4
                 ('lit', 1, tbl), 0x321C, 0x6022, 0x000B, 0x0009]   # r0 = tbl[count & 3]; rts
    elif ret > 0x7F or ret < 0:
        code += [('lit', 0, _u(ret)), 0x000B, 0x0009]
    else:
        code += [0x000B, 0xE000 | ret]
    if len(code) % 2:
        code.append(0x0009)
    lits, out = [], []
    for i, x in enumerate(code):
        if isinstance(x, tuple):
            at = len(code) * 2 + 4 * len(lits)
            lits.append(x[2])
            x = 0xD000 | x[1] << 8 | (at - ((2 * i + 4) & ~3)) // 4
        out.append(x)
    rec = c.t.bytes(struct.pack('<%dH' % len(out), *out) + struct.pack('<%dI' % len(lits), *lits))
    jump = struct.pack('<3H', 0xD001, 0x402B, 0x0009) + (b'\x09\x00' if addr % 4 == 0 else b'')
    for i, x in enumerate(jump + struct.pack('<I', rec)):
        c.t.poke8(addr + i, x)


def _lib(t, pvm=False):
    """the callees of the loaders replaced by recorders, with what each gives back chosen for this run"""
    c = _Calls(t)
    c.cell = t.words([t.buf(0x6000)])            # room for the log (the default is 0x600 bytes)
    R = t.rng
    fd = R.choice((ARENA + 0x100,) * 9 + (0,))
    nsect = R.choice((0, 1, 2, 3, 5, 7))
    buf = t.buf(0x4000)
    size = R.choice((0x800, 0x1000, 0x1800, 0x2000, 0x2800, -0x400))
    P = R.choice((ARENA + 0x200,) * 9 + (0,))
    gi = R.choice((-1, 5, 0x11))
    typ = R.choice(TYPES[:3] + (0x40000000,))
    wh = R.choice((0x00100010, 0x00200004, 0x00080008))
    mng = R.choice((0, 1, 3))
    mng_blk, sys_blk = t.buf(0x40), t.buf(0x40)
    _rec(c, NJ['njInitTextureErrStat'], '', 0, 1)
    _rec(c, NJ['njCheckAttrGlobalIndex'], 'pi--', _u(R.choice((0,) * 8 + (2, -1))), 2,
         put=((2, [gi]), (3, [R.choice((0, 3, 9))])))
    _rec(c, NJ['njCheckFileName'], '-pb4', 0, 3)
    _rec(c, NJ['gdFsOpen'], '-i', fd, 4)
    _rec(c, NJ['gdFsGetFileSctSize'], 'p-', 0, 5, put=((1, [nsect]),))
    _rec(c, NJ['nuGetTextureBuffer'], '--', 0, 6, put=((0, [buf]), (1, [size])))
    _rec(c, NJ['gdFsRead'], 'pip', R.choice(([0, 0, 0, 0], [1, 0, 0, 0], [0, 1, 0, 0], [0, 0, 1, 0])), 7)
    _rec(c, NJ['gdFsClose'], 'p', 0, 8)
    _rec(c, NJ['gdFsGetStat'], 'p', R.choice((3, 4)), 9)
    _rec(c, NJ['gdFsGetErrStat'], 'p', R.choice((5, 6)), 10)
    _rec(c, NJ['njLoadPvrHeader'], '--p', _u(P), 11, put=((0, [typ, wh]), (1, [0x22])))
    _rec(c, NJ['njEntryTextureManageNum'], 'piiib8-', _u(R.choice((0,) * 8 + (1, -1))), 12,
         put_stack=((1, [mng]),))
    _rec(c, NJ['njLoadTexturePartManageNum'], 'ipii', R.choice(([0, 0, 0, 0], [-1, 0, 0, 0], [0, -1, 0, 0])), 13)
    _rec(c, NJ['njReleaseTextureManageNum'], 'i', 0, 14)
    _rec(c, NJ['njLoadTextureManageNum'], 'ip', _u(R.choice((0, 0, -1))), 15)
    _rec(c, NJ['njLoadTextureFinishDMA'], '', 1, 16)
    _rec(c, NJ['njSearchTextureManageNum'], 'iii-', _u(R.choice((-1, 0, 0, 1))), 17, put=((3, [mng]),))
    _rec(c, NJ['njGetTexManageNum'], '--', _u(R.choice((0, 1, -1))), 18,
         put=((0, [mng_blk]), (1, [sys_blk])))
    _rec(c, NJ['njLinkTexlist'], 'pii', 0, 19)
    _rec(c, NJ['njSetPaletteBank'], 'i', 0, 20)
    _rec(c, NJ['njSetPaletteMode'], 'i', 0, 21)
    _rec(c, NJ['njSetPaletteData'], 'iip', 0, 22)
    _rec(c, NJ['syMemCopy'], 'ppi', 0, 23)
    return c


def _loader(t):
    n = t.u32(1, 4)
    lst = _texlist(t, n)
    _lib(t)
    t.ret = 'r0'
    return [lst, t.u32(0, n - 1)]

    n = t.u32(1, 4)
    lst = _texlist(t, n)
    _lib(t)
    t.ret = 'r0'
    return [lst, t.u32(0, n - 1)]


def nuLoadTextureLN(t):
    return _loader(t)


def nuLoadFileTexture(t):
    return _loader(t)


def nuLoadMemoryTexture(t):
    return _loader(t)


def nuLoadSurfaceTexture(t):
    return _loader(t)


def nuLoadSysAreaTexture(t):
    return _loader(t)


def nuLoadTexture(t):
    n = t.rng.choice((0, 1, 2, 3))
    lst = _texlist(t, n)
    _lib(t)
    t.ret = 'r0'
    return [lst]


def nuLoadTextureNum(t):
    n = t.u32(1, 4)
    lst = _texlist(t, n)
    c = _lib(t)
    _rec(c, NJ['njGetCurrentTexList'], '', lst, 24)
    t.ret = 'r0'
    return [t.u32(0, n - 1)]


def nu_work_set(t):
    return [t.buf(0x40)]


def nu_work_alloc(t):
    t.poke32(WORK_BASE, t.buf(0x40))
    t.poke32(WORK_POS, ARENA + t.u32(0, 0x3FF))
    t.ret = 'r0'
    return [t.u32(0, 0x200)]


def nu_work_seek(t):
    t.poke32(WORK_BASE, t.buf(0x40))
    t.poke32(WORK_POS, t.u32(0, 0xFFFFFFFF))
    return [t.u32(0, 0xFFFFFFFF) if t.u32(0, 1) else t.u32(0, 0x3FF), t.u32(0, 3)]


def nu_copy2(t):
    return [t.buf(4), t.buf(4)]


def nu_copy4(t):
    return [t.buf(8), t.buf(8)]


def nu_pvm_size(t):
    t.ret = 'r0'
    return [t.u32(0, 0xFFFFFFFF)]


def _pvm_size(flags):
    f = flags & 0xFFFF
    n = 30 if f & 1 else 2
    for bit, k in ((2, 2), (4, 2), (8, 4), (0x400, 2)):
        if f & bit:
            n += k
    return n


def _chunks(t, sz_entries, count):
    """the PVM's chunks after the entries: random other kinds, and palettes; then the PVRT headers and data"""
    out = bytearray()
    for _ in range(t.u32(0, 4)):
        kind = t.rng.choice((MDLN, CONV, PVMI, IMGC, COMM, 0x12345678, LPVP, LPVP))
        if kind == LPVP:
            bank = t.rng.choice((6, 6, 2, 0))
            cnt = t.rng.choice((0, 1, 2, 3, 3))
            sz = 4 if bank == 6 else 2
            out += struct.pack('<I', kind) + struct.pack('<IHhhh', 8 + cnt * sz, t.u32(0, 3), bank, t.u32(0, 5), cnt)
            out += bytes(t.rng.randrange(256) for _ in range(cnt * sz))
        else:
            body = t.u32(0, 12)
            out += struct.pack('<II', kind, body) + bytes(t.rng.randrange(256) for _ in range(body))
    heads = max(count, 1)
    for i in range(heads):
        datalen = t.u32(0, 40)
        tag = TRVP if i == 0 or heads < 2 or t.u32(0, 3) else 0x12345678
        out += struct.pack('<IIIHH', tag, 8 + datalen, t.u32(0, 3), 0, 0)[:16]
        out += bytes(t.rng.randrange(256) for _ in range(datalen))
    return out


def nuSetTexListToPvmM(t):
    count = t.u32(1, 4)
    lst = _texlist(t, count)
    flags = t.u32(0, 0xFFFF)
    sz = _pvm_size(flags)
    ent = bytes(t.rng.randrange(256) for _ in range(count * sz + 64))
    buf = t.bytes(ent)
    t.poke32(WORK_BASE, buf)
    t.poke32(WORK_POS, buf)
    _lib(t)
    pvmh = t.bytes(struct.pack('<IiHh', HMVP, 0, flags, count))
    t.ret = None
    return [lst, sz, pvmh]


def nuSearchPvrChunkM(t):
    body = _chunks(t, 0, 0)
    base = t.bytes(bytes(body))
    t.poke32(WORK_BASE, base)
    t.poke32(WORK_POS, base)
    _lib(t)
    return []


def _pvm_image(t, count, flags):
    """a PVM in memory: PVMH, its entries (the first word of each: its number), the chunks, the PVRT headers"""
    sz = _pvm_size(flags)
    entries = bytearray()
    for i in range(count):
        e = bytearray(t.rng.randrange(256) for _ in range(sz))
        e[0:2] = struct.pack('<H', i if t.u32(0, 5) else t.u32(0, 0xFFFF))
        entries += e
    pad = t.u32(0, 3) * 4
    nextptr = 4 + count * sz + pad
    chunks = _chunks(t, sz, count) if count else _chunks(t, sz, 0)
    head = struct.pack('<IiHh', HMVP, nextptr, flags, count)
    body = head + bytes(entries) + bytes(pad) + bytes(chunks)
    if t.u32(0, 11) == 0:                        # a bad PVMH tag: the loader refuses it
        body = struct.pack('<I', 0x12345678) + body[4:]
    return t.bytes(body)


def nuLoadTexturePvmMemory(t):
    count = t.u32(0, 3)
    flags = t.rng.choice((0, 0x1, 0x3, 0x8, 0xF, 0x40F, 0xFFF, 0x408, 0x400))
    lst = _texlist(t, count)
    p = _pvm_image(t, count, flags) if t.u32(0, 15) else 0
    _lib(t)
    t.ret = 'r0'
    return [p, lst]




# the loaders' error paths follow from several choices at once: more runs for the two long loaders, so that
# every path is taken in some run (the harness takes a test's `calls`)
nuLoadFileTexture.calls = 60
nuLoadTexturePvmMemory.calls = 120
for _f in (nuLoadTextureLN, nuLoadMemoryTexture, nuLoadSurfaceTexture, nuLoadSysAreaTexture, nuLoadTexture):
    _f.calls = 60
