"""tests for match/src/nu_texreq.c (tools/difftest.py; match/GUIDE.md says how they are written).

The request keeps its state in the game's globals (8C13B258 to 8C0DAB10): each test sets the ones its routine reads.
What the states call (the GD file system, the texture manager, Ninja's texture loader) is replaced by recorders (as in
nu_texture.py: they log their arguments, and give back the test's choice), so each state runs deep in its own code,
the same in both runs. nuLoadTextureReq's test replaces the LN it calls by a recorder too."""
import re
import struct

from common import ARENA
from model import _Calls

G = {'mode': 0x8C13B258, 'index': 0x8C13B25C, 'fd': 0x8C13B260, 'pvrh': 0x8C13B264, 'sectors': 0x8C13B26C,
     'chunk': 0x8C13B270, 'left': 0x8C13B274, 'size': 0x8C13B278, 'p': 0x8C13B27C, 'dma_try': 0x8C13B280,
     'stat_try': 0x8C13B284, 'buf': 0x8C13B288, 'bufsize': 0x8C13B28C, 'more': 0x8C0DAAE0, 'keep': 0x8C0DAAE4,
     'halt': 0x8C0DAAE8, 'mem': 0x8C0DAAEC, 'list': 0x8C0DAAF4, 'tex': 0x8C0DAAF8, 'n': 0x8C0DAAFC,
     'mng': 0x8C0DAB00, 'gi': 0x8C0DAB04, 'bank': 0x8C0DAB08, 'offset': 0x8C0DAB0C}
TEXMANAGE, USER_GI = 0x8C11EF48, 0x8C0DA4A0             # _nj_texmanage, _nj_user_globalIndex
TYPES = (0, 0x40000000, 0x8000000, 0x4000000, 0x10000000, 0x1C000000)
FD = ARENA + 0x100

NJ = {                                                    # the game's callees, as names_sdk.tsv gives them
    'njInitTextureErrStat': 0x8C05D148, 'njCheckAttrGlobalIndex': 0x8C03CD00, 'njCheckFileName': 0x8C05C1E0,
    'gdFsOpen': 0x8C0237D8, 'gdFsGetFileSctSize': 0x8C022F32, 'nuGetTextureBuffer': 0x8C06EC74,
    'gdFsReqRd32': 0x8C023170, 'gdFsGetStat': 0x8C023490, 'gdFsGetErrStat': 0x8C0235EC,
    'gdFsClose': 0x8C022EE0, 'gdFsStopRd': 0x8C0234BE, 'njLoadPvrHeader': 0x8C05C6A8,
    'njCalcTextureSize2': 0x8C03D378, 'njEntryTextureManageNum': 0x8C05CFA6, 'njLoadTexturePart': 0x8C05C5B2,
    'njLoadTextureFinishDMA': 0x8C05C894, 'njReleaseTextureManageNum': 0x8C05CF8C,
    'nuLoadTextureReqLN': 0x8C06F652,
}

# one letter an argument: i an integer, p a pointer compared by value, '-' one not noted (a pointer into the
# routine's own stack frame, whose place may differ in our compiled code); b4 the 4 bytes a pointer gives
SIGS = {
    'njInitTextureErrStat': '', 'njCheckAttrGlobalIndex': 'pipp>i', 'njCheckFileName': '-pb4',
    'gdFsOpen': '-i>p', 'gdFsGetFileSctSize': 'pp>i', 'nuGetTextureBuffer': 'pp', 'gdFsReqRd32': 'pip>i',
    'gdFsGetStat': 'p>i', 'gdFsGetErrStat': 'p>i', 'gdFsClose': 'p', 'gdFsStopRd': 'p>i',
    'njLoadPvrHeader': 'p-p>p', 'njCalcTextureSize2': 'p>i', 'njEntryTextureManageNum': 'piiipp>i',
    'njLoadTexturePart': 'ppii>i', 'njLoadTextureFinishDMA': '>i', 'njReleaseTextureManageNum': 'i',
    'nuLoadTextureReqLN': 'pi>i',
}


def _u(v):
    return v & 0xFFFFFFFF


def _rec(c, addr, sig, ret, tag, put=(), put_stack=()):
    """a recorder at the callee addr (as in nu_texture.py): logs the arguments as sig gives them, writes put's words
    where an argument points and put_stack's where a stack argument points, and returns ret (a list: one value per
    call, the last repeated)"""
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
    if isinstance(ret, (list, tuple)):
        cc = c.t.words([0])
        tbl = c.t.words([_u(x) for x in (list(ret) + [ret[-1]] * 4)[:4]])
        code += [('lit', 1, cc), 0x6212, 0x6323, 0x7301, 0x2132,
                 0xE003, 0x2209, 0x4208,
                 ('lit', 1, tbl), 0x321C, 0x6022, 0x000B, 0x0009]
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


def _attr(t):
    return t.rng.choice(TYPES) | t.u32(0, 0x3FFFFF)


def _texlist(t, n):
    """an NJS_TEXLIST of n textures (NJS_TEXNAMEs: filename, attr, texaddr); returns the list and its first texture"""
    words = []
    for _ in range(max(n, 1)):
        words += [t.buf(0x20), _attr(t), t.u32(0, 0xFFFFFFFF)]
    tex = t.words(words)
    return t.words([tex, n]), tex


def _lib(t):
    """the callees of the states, replaced by recorders with the test's choices (a test may give one another)"""
    c = _Calls(t)
    c.cell = t.words([t.buf(0x6000)])
    R = t.rng
    buf = t.buf(0x4000)
    _rec(c, NJ['njInitTextureErrStat'], SIGS['njInitTextureErrStat'], 0, 1)
    _rec(c, NJ['njCheckAttrGlobalIndex'], SIGS['njCheckAttrGlobalIndex'], _u(R.choice((1, -1, 0, 0, 2))), 2,
         put=((2, [R.choice((-1, 5, 0x11))]), (3, [R.choice((0, 3, 9))])))
    _rec(c, NJ['njCheckFileName'], SIGS['njCheckFileName'], 0, 3)
    _rec(c, NJ['gdFsOpen'], SIGS['gdFsOpen'], R.choice((FD,) * 9 + (0,)), 4)
    _rec(c, NJ['gdFsGetFileSctSize'], SIGS['gdFsGetFileSctSize'], 0, 5,
         put=((1, [R.choice((0, 1, 2, 3, 5, 7))]),))
    _rec(c, NJ['nuGetTextureBuffer'], SIGS['nuGetTextureBuffer'], 0, 6,
         put=((0, [buf]), (1, [R.choice((0x800, 0x1000, 0x1800, 0x2000, 0x2800, -0x400))])))
    _rec(c, NJ['gdFsReqRd32'], SIGS['gdFsReqRd32'], R.choice((0, 0, 0, 1, -1)), 7)
    _rec(c, NJ['gdFsClose'], SIGS['gdFsClose'], 0, 8)
    _rec(c, NJ['gdFsGetStat'], SIGS['gdFsGetStat'], R.choice((1, 2, 0, 3, 4, 5, 6, -1, 7)), 9)
    _rec(c, NJ['gdFsGetErrStat'], SIGS['gdFsGetErrStat'], R.choice((5, 6)), 10)
    _rec(c, NJ['gdFsStopRd'], SIGS['gdFsStopRd'], R.choice((0, 0, 2)), 11)
    _rec(c, NJ['njLoadPvrHeader'], SIGS['njLoadPvrHeader'], R.choice((0, 0, FD + 0x20)), 12,
         put=((0, [R.choice((0x00000001, 0x00000003, 0x00000007)), R.choice((0x00100010, 0x00080008))]),
              (1, [R.choice((-1, 9))])))
    _rec(c, NJ['njCalcTextureSize2'], SIGS['njCalcTextureSize2'], R.choice((0x800, 0x1000, 0x2000)), 13)
    _rec(c, NJ['njEntryTextureManageNum'], SIGS['njEntryTextureManageNum'], R.choice((1, 0, -1, 2)), 14,
         put_stack=((1, [R.choice((0, 1, 3))]),))
    _rec(c, NJ['njLoadTexturePart'], SIGS['njLoadTexturePart'], R.choice((0, 0, -1)), 15)
    _rec(c, NJ['njLoadTextureFinishDMA'], SIGS['njLoadTextureFinishDMA'], R.choice((1, 1, 0, 2)), 16)
    _rec(c, NJ['njReleaseTextureManageNum'], SIGS['njReleaseTextureManageNum'], 0, 17)
    return c


def nuLoadTextureReq(t):
    n = t.u32(1, 4)
    lst, _ = _texlist(t, n)
    t.poke32(G['index'], t.u32(0, n))
    c = _lib(t)
    _rec(c, NJ['nuLoadTextureReqLN'], SIGS['nuLoadTextureReqLN'], t.rng.choice((-1, 0, 0, 1, 1, 2, -3)), 18)
    t.ret = 'r0'
    return [lst]


def nuLoadTextureReqLN(t):
    n = t.u32(1, 3)
    lst, tex = _texlist(t, n)
    idx = t.u32(0, n - 1)
    if t.u32(0, 2) == 0:                    # a load under way: the state at the mode is run first
        t.poke32(G['mode'], t.rng.choice((2, 3, 4, 5, 6, 7, 8, 9)))
        t.poke32(G['list'], lst)
        t.poke32(G['n'], idx)
        t.poke32(G['tex'], tex + 12 * idx)
        t.poke32(G['fd'], FD)
        t.poke32(G['buf'], t.buf(0x4000))
        t.poke32(G['p'], t.buf(0x100))
        t.poke32(G['chunk'], t.u32(0, 4))
        t.poke32(G['left'], t.u32(0, 5))
        t.poke32(G['size'], t.u32(0, 0x3000))
        t.poke32(G['offset'], t.rng.choice((0, 0x800)))
        t.poke32(G['stat_try'], t.u32(0, 3))
        t.poke32(G['dma_try'], t.u32(0, 3))
        t.poke32(G['mng'], t.u32(0, 2))
        t.poke32(G['mem'], t.u32(0, 1))
        systems = [t.buf(0x40) for _ in range(3)]
        t.poke32(TEXMANAGE, t.bytes(b''.join(struct.pack('<6I', 0, 0, 0, s, 0, 0) for s in systems)))
    c = _lib(t)
    # a state that gives control back with the loop still going, every time (a status or result that never
    # changes), would loop here for ever: the loop's own run takes the values that move it on (their own tests
    # cover the others)
    _rec(c, NJ['gdFsGetStat'], SIGS['gdFsGetStat'], t.rng.choice((1, 1, 2, 0, 3, 4, 5)), 9)
    _rec(c, NJ['njEntryTextureManageNum'], SIGS['njEntryTextureManageNum'], t.rng.choice((1, 0, -1)), 14,
         put_stack=((1, [t.rng.choice((0, 1, 3))]),))
    t.ret = 'r0'
    return [lst, idx]


def nuLoadTextureReqStart(t):
    n = t.u32(0, 3)
    lst, tex = _texlist(t, n + 1)
    e = tex + 12 * n
    t.poke32(G['list'], lst)
    t.poke32(G['n'], n)
    t.poke32(G['tex'], e)
    t.poke32(e + 4, t.rng.choice(TYPES) | t.u32(0, 0xFFFF))
    _lib(t)
    t.ret = 'r0'
    return []


def nuLoadTextureReqFileOpen(t):
    n = t.u32(0, 1)
    lst, tex = _texlist(t, 2)
    t.poke32(G['list'], lst)
    t.poke32(G['n'], n)
    t.poke32(G['tex'], tex + 12 * n)
    t.poke32(tex + 12 * n + 4, t.u32(0, 0x3FFFFFFF))              # a file: bit 30 clear
    _lib(t)
    t.ret = 'r0'
    return []


def nuLoadTextureReqFileRead(t):
    t.poke32(G['fd'], FD)
    t.poke32(G['buf'], t.buf(0x4000))
    t.poke32(G['chunk'], t.u32(0, 4))
    t.poke32(G['left'], t.u32(0, 5))
    t.poke32(G['n'], t.u32(0, 3))
    _lib(t)
    t.ret = 'r0'
    return []


def nuLoadTextureReqFileReadWait(t):
    t.poke32(G['fd'], FD)
    t.poke32(G['offset'], t.rng.choice((0, 0x800)))
    t.poke32(G['stat_try'], t.rng.choice((0, 5, 998, 999, 1000, 1001)))
    t.poke32(G['n'], t.u32(0, 3))
    _lib(t)
    t.ret = 'r0'
    return []


def nuLoadTextureReqFileHeader(t):
    p = t.buf(0x100)
    t.poke32(G['p'], p)
    t.poke32(G['size'], t.u32(0, 0x4000))
    t.poke32(G['gi'], t.rng.choice((0xFFFFFFFF, 5)))
    t.poke32(USER_GI, t.u32(0, 0xFFFF))
    t.poke32(G['n'], t.u32(0, 3))
    t.poke32(G['fd'], FD)
    c = _lib(t)
    _rec(c, NJ['njLoadPvrHeader'], SIGS['njLoadPvrHeader'], t.rng.choice((0, p + 0x20, p + 0x20)), 12,
         put=((0, [t.rng.choice((1, 3)), 0x00100010]), (1, [t.rng.choice((-1, 9))])))
    t.ret = 'r0'
    return []


def nuLoadTextureReqMemoryHeader(t):
    data = t.buf(0x40)
    blk = bytearray(0x40)
    struct.pack_into('<I', blk, 0, data)                          # the texture's data (the first word)
    struct.pack_into('<I', blk, 4, t.rng.choice(TYPES) | t.u32(0, 255))
    struct.pack_into('<H', blk, 16, t.u32(1, 0xFFFF))
    struct.pack_into('<H', blk, 20, t.u32(1, 0xFFFF))
    blk_addr = t.bytes(bytes(blk))
    n = t.u32(0, 1)
    lst, tex = _texlist(t, 2)
    t.poke32(G['list'], lst)
    t.poke32(G['n'], n)
    t.poke32(G['tex'], t.words([blk_addr, _attr(t), 0]))         # its filename: the block
    t.poke32(USER_GI, t.u32(0, 0xFFFF))
    t.poke32(G['gi'], t.rng.choice((0xFFFFFFFF, 5)))
    c = _lib(t)
    _rec(c, NJ['njLoadPvrHeader'], SIGS['njLoadPvrHeader'],
         [t.rng.choice((0, 0, data)), t.rng.choice((0, data))], 12,
         put=((1, [t.rng.choice((-1, 9))]),))
    t.ret = 'r0'
    return []


def nuLoadTextureReqGetSurface(t):
    n = t.u32(0, 1)
    lst, tex = _texlist(t, 2)
    t.poke32(G['list'], lst)
    t.poke32(G['n'], n)
    t.poke32(G['gi'], t.rng.choice((0xFFFFFFFF, 5)))
    t.poke32(G['bank'], t.u32(0, 3))
    t.poke32(G['mem'], t.u32(0, 1))
    t.poke32(G['fd'], FD)
    _lib(t)
    t.ret = 'r0'
    return []


def nuLoadTextureReqLoad(t):
    n = t.u32(0, 1)
    lst, tex = _texlist(t, 2)
    t.poke32(G['list'], lst)
    t.poke32(G['n'], n)
    t.poke32(G['mng'], t.u32(0, 2))
    systems = [t.buf(0x40) for _ in range(3)]                    # NJS_TEXMANAGE entries: texsys at +12
    entries = b''.join(struct.pack('<6I', 0, 0, 0, s, 0, 0) for s in systems)
    t.poke32(TEXMANAGE, t.bytes(entries))
    t.poke32(G['p'], t.buf(0x100))
    t.poke32(G['offset'], t.u32(0, 0x1000))
    t.poke32(G['size'], t.u32(0, 0x1000))
    t.poke32(G['mem'], t.u32(0, 1))
    t.poke32(G['fd'], FD)
    _lib(t)
    t.ret = 'r0'
    return []


def nuLoadTextureReqLoadWaitDma(t):
    n = t.u32(0, 1)
    lst, tex = _texlist(t, 2)
    t.poke32(G['list'], lst)
    t.poke32(G['n'], n)
    t.poke32(G['dma_try'], t.u32(0, 10))
    t.poke32(G['left'], t.rng.choice((-1, 0, 1, 2)))
    t.poke32(G['mem'], t.u32(0, 1))
    t.poke32(G['mng'], t.u32(0, 2))
    t.poke32(G['fd'], FD)
    _lib(t)
    t.ret = 'r0'
    return []


def nuGetLoadTextureReqMode(t):
    t.poke32(G['mode'], t.u32(0, 9))
    t.ret = 'r0'
    return []


def nuLoadTextureReqStop(t):
    t.poke32(G['mode'], t.rng.choice((9, 9, 0, 3, 8)))
    t.poke32(G['index'], t.u32(0, 5))
    t.poke32(G['n'], t.u32(0, 3))
    t.poke32(G['fd'], FD)
    _lib(t)
    t.ret = 'r0'
    return []


nuLoadTextureReq.calls = 60
nuLoadTextureReqLN.calls = 60
nuLoadTextureReqFileReadWait.calls = 60
nuLoadTextureReqFileOpen.calls = 60
nuLoadTextureReqFileHeader.calls = 60
nuLoadTextureReqMemoryHeader.calls = 60
nuLoadTextureReqGetSurface.calls = 60
nuLoadTextureReqLoadWaitDma.calls = 60
