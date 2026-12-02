"""tests for match/src/nj_texman.c (tools/difftest.py; match/GUIDE.md says how they are written).

The texture manager's own tables (the manage entries, the texture systems, the state) are built in the test's memory
and pointed at by the program's globals (poked). Kamui's routines (kmFreeTexture, kmyCopyToTexture ...) and the
Ninja routine njCheckTextureFormatLow are replaced by recorders (model.py's _Calls) that log their arguments and
give back what the test chooses: their work touches the PVR, which the test cannot run. Everything else the
routines call runs as the game's code, in both runs. Each routine's path is chosen by the call's number (_k)."""
import struct

from common import ARENA
from model import _Calls

M = 0xFFFFFFFF
TEXMAN, TEXMAN_N, TEXSYS, TEXSYS_N = 0x8C11EF48, 0x8C11EF4C, 0x8C11EF50, 0x8C11EF54
STATE, FLAGS, PAL_BPP, TEXERR = 0x8C11ECC8, 0x8C11ECF0, 0x8C11EF88, 0x8C11EF60
KM_FREE, KM_PAL, KM_COPY = 0x8C0304E0, 0x8C039920, 0x8C0353E0
KM_CONFIRM, KM_ALLOC_SVQ, KM_ALLOC, KM_CALLBACK = 0x8C0341AE, 0x8C034A80, 0x8C034800, 0x8C03A220
CHECK_FMT, SYMEMCOPY4 = 0x8C03CE30, 0x8C029D8C
TYPES_PAL = (0x500, 0x600, 0x700, 0x800, 0x1300, 0x1400, 0x1500, 0x1600)
TYPE_TEX = 0x20000                  # a texture format that is not palettised (the type's high word)

COUNTS = {}

# the instructions no run here reaches, with the reason (match/GUIDE.md)
UNREACHED = {
    'njEntryTextureManageNum': 'njSearchTextureManageNum returns only -1, 0 or 1 (every return of its code), so the '
                               'switch\'s default (8C05CFD0, 8C05CFD2) is never taken',
    'njSetPaletteData': 'the 16-bit loop stores into the PVR\'s palette RAM (0xA05F9000 and up), which the harness does '
                        'not model: the first store faults in both runs (compared as the same), so the loop\'s tail after '
                        'it (8C05A1D6 to 8C05A1DC) never runs here',
}


def _k(name, n=25):
    """the number of this call of the routine's test, modulo n: the 25 calls take the cases in turn"""
    c = COUNTS.get(name, 0)
    COUNTS[name] = c + 1
    return c % n


def _kamui(t, check=0, alloc=0, conf=0, svq=0):
    """the Kamui routines and njCheckTextureFormatLow, replaced by recorders: their returns chosen here"""
    c = _Calls(t)
    c.cell = t.words([t.buf(0x6000)])
    c.replace(KM_FREE, 'p', 0, 1)
    c.replace(KM_PAL, 'i', 0, 2)
    c.replace(KM_COPY, 'ppii', 0, 3)
    c.replace(CHECK_FMT, 'piii', check, 4)
    c.replace(KM_CONFIRM, 'pipip', conf, 5)
    c.replace(KM_ALLOC_SVQ, 'iip', svq, 6)
    c.replace(KM_ALLOC, 'iip', alloc, 7)
    c.replace(KM_CALLBACK, 'i', 0, 8)
    c.replace(SYMEMCOPY4, 'ppi', 0, 9)
    return c


def _sys(gi, count=0, typ=0x20002, w=32, h=32, ts=0x100, fs=0, ps=0):
    """an NJS_TEXSYSTEM (0x28 bytes): globalIndex, the surface (Type, BitDepth, PixelFormat, nWidth, nHeight,
    TextureSize, fSurfaceFlags, pSurface), count"""
    return struct.pack('<10I', gi & M, typ & M, 0, 0, w, h, ts, fs, ps, count & M)


def _mng(bank=M, texsys=0, count=0, texflag=0, tsp=0, texp=0):
    """an NJS_TEXMANAGE (0x18 bytes): tspparam, texparam, bank, texsys, count, texflag"""
    return struct.pack('<6I', tsp & M, texp & M, bank & M, texsys, count & M, texflag & M)


def _systems(t, syss):
    """the texture systems in memory; their addresses"""
    base = t.bytes(b''.join(syss))
    return [base + 0x28 * i for i in range(len(syss))]


def _manage(t, mngs):
    """the manage entries in memory (the texsys pointers already made); their addresses"""
    base = t.bytes(b''.join(mngs))
    return [base + 0x18 * i for i in range(len(mngs))]


def _globals(t, mng_addrs, sys_addrs):
    t.poke32(TEXMAN, mng_addrs[0])
    t.poke32(TEXMAN_N, len(mng_addrs))
    t.poke32(TEXSYS, sys_addrs[0] if sys_addrs else 0)
    t.poke32(TEXSYS_N, len(sys_addrs))


def _state(t, texlist=0):
    st = t.buf(0x40)
    t.poke32(STATE, st)
    if texlist:
        t.poke32(st + 0x28, texlist)
    return st


def _texlist(t, entries):
    """an NJS_TEXLIST (textures, nbTexture) over NJS_TEXNAMEs (filename, attr, texaddr)"""
    tex = t.words([w for e in entries for w in e])
    return t.words([tex, len(entries)])


def _pvrh_in(t, typ, w=32, h=32):
    return t.bytes(struct.pack('<IHH', typ & M, w, h))


# ---------------------------------------------------------------- the initialisation and the state

def njInitTextureEx(t):
    k = _k('njInitTextureEx')
    nm = (3, 0, -1, 1, 2)[k % 5]
    ns = (2, -1, 0, 4, 1)[k // 5 % 5]
    return [t.buf(24 * 4), M & nm if nm < 0 else nm, t.buf(40 * 4), M & ns if ns < 0 else ns]


def njInitTexManage(t):
    k = _k('njInitTexManage')
    n = (3, 0, -1, 2, 1)[k % 5]
    return [t.buf(24 * 3), M & n if n < 0 else n]


def njInitTexSystem(t):
    k = _k('njInitTexSystem')
    n = (2, -1, 0, 3, 1)[k % 5]
    return [t.buf(40 * 3), M & n if n < 0 else n]


def njSetTexture(t):
    t.ret = 'r0'
    _state(t)
    return [t.buf(12)]


def njSetTextureNum(t):
    t.ret = 'r0'
    k = _k('njSetTextureNum')
    mngs = [t.words([t.u32(0, M), t.u32(0, M), 0, 0, 0, 0]) for _ in range(4)]
    entries = [[t.buf(8), t.u32(0, 0xFFFF), mngs[i]] for i in range(4)]
    tl = _texlist(t, entries)
    _state(t, tl)
    return [k % 4]


def njInitTextureErrStat(t):
    t.poke32(TEXERR, t.u32(0, M))
    return []


def njSetTextureName(t):
    return [t.buf(12), t.u32(0, M), t.u32(0, M), t.u32(0, M)]


# ---------------------------------------------------------------- the manage entries and the systems

def njGetTexManageNum(t):
    k = _k('njGetTexManageNum')
    sa = _systems(t, [_sys(0x51, count=1), _sys(-1)])            # sa[1] is free
    case = k % 5
    if case == 0:       # a free entry (the 2nd) and a free system: both given back
        m = _manage(t, [_mng(texsys=sa[0], count=1), _mng(), _mng(texsys=sa[0], count=1)])
        psys = t.buf(4)
    elif case == 1:     # psys not wanted: the entry's index
        m = _manage(t, [_mng(texsys=sa[0], count=1), _mng()])
        psys = 0
    elif case == 2:     # no entry free
        m = _manage(t, [_mng(texsys=sa[0], count=1), _mng(texsys=sa[0], count=2)])
        psys = t.buf(4)
    elif case == 3:     # an entry free, no system free
        m = _manage(t, [_mng(texsys=sa[0], count=1), _mng()])
        psys = t.buf(4)
        sa = _systems(t, [_sys(0x51, count=1), _sys(0x52, count=1)])
        _globals(t, m, sa)
        return [t.buf(4), psys]
    else:               # no entries at all
        m = _manage(t, [_mng(texsys=sa[0], count=1)])
        _globals(t, [m[0]], sa)
        t.poke32(TEXMAN_N, 0)
        return [t.buf(4), t.buf(4)]
    _globals(t, m, sa)
    return [t.buf(4), psys]


def njSearchTexManage(t):
    t.ret = 'r0'
    k = _k('njSearchTexManage')
    sa = _systems(t, [_sys(0x61, count=1), _sys(0x62, count=1)])
    m = _manage(t, [_mng(), _mng(texsys=sa[0]), _mng(texsys=sa[1])])
    _globals(t, m, sa)
    return [(0x61, 0x62, 0x99)[k % 3]]


def njSearchTexManageBank(t):
    t.ret = 'r0'
    k = _k('njSearchTexManageBank')
    sa = _systems(t, [_sys(0x61, count=1), _sys(0x62, count=1)])
    m = _manage(t, [_mng(bank=1), _mng(bank=2, texsys=sa[0]), _mng(bank=2, texsys=sa[1])])
    _globals(t, m, sa)
    gi, bank = ((0x61, 2), (0x62, 2), (0x61, 1), (0x61, 9))[k % 4]
    return [gi, bank]


def njFreeTexManage(t):
    k = _k('njFreeTexManage')
    sysc, mc = (1, 2, 0, 0)[k % 4], (2, 0, 0, 1)[k % 4]
    s = _systems(t, [_sys(0x71, count=sysc)])[0]
    m = _manage(t, [_mng(bank=4, texsys=s, count=mc, texflag=7, tsp=3, texp=5)])[0]
    _globals(t, [m], [s])
    return [m]


def njCheckPaletteType(t):
    t.ret = 'r0'
    k = _k('njCheckPaletteType')
    vals = TYPES_PAL + (TYPE_TEX, 0x200)
    return [vals[k % len(vals)] | t.u32(0, 0xFF)]


def njSearchTextureManageNum(t):
    t.ret = 'r0'
    k = _k('njSearchTextureManageNum')
    case = k % 6
    G = 0x21
    sa = _systems(t, [_sys(G, count=1), _sys(0x22, count=2)])
    if case == 5:       # palettised, the entries all taken: no room for a new one
        m = _manage(t, [_mng(bank=5, texsys=sa[0], count=1, texflag=0x77), _mng(texsys=sa[1], count=1)])
    else:
        m = _manage(t, [_mng(bank=5, texsys=sa[0], count=1, texflag=0x77), _mng()])
    _globals(t, m, sa)
    typ = (TYPE_TEX, TYPE_TEX, 0x500, 0x500, 0x500, 0x500)[case]
    gi = (G, 0x99, 0x99, G, G, G)[case]
    bank = (5, 5, 5, 5, 9, 9)[case]
    return [gi, bank, typ, t.buf(4)]


def njSetTextureManageNum(t):
    t.ret = 'r0'
    k = _k('njSetTextureManageNum')
    case = k % 4
    G0, G = 0x31, 0x32
    sa = _systems(t, [_sys(G0, count=1), _sys(-1)])
    if case == 3:       # no entry free
        m = _manage(t, [_mng(texsys=sa[0], count=1), _mng(texsys=sa[0], count=1)])
    else:
        m = _manage(t, [_mng(texsys=sa[0], count=1), _mng()])
    _globals(t, m, sa)
    _kamui(t, check=2 if case == 2 else 0, alloc=0, conf=0)
    typ = (TYPE_TEX, 0x500, TYPE_TEX, TYPE_TEX)[case]
    gi = (G, -1, G, G)[case]
    bank = (4, 6, 4, 4)[case]
    return [gi, bank, _pvrh_in(t, typ)]


def njLinkTexlist(t):
    k = _k('njLinkTexlist')
    s = _systems(t, [_sys(1)])[0]
    m = _manage(t, [_mng(texsys=s), _mng(), _mng()])
    _globals(t, m, [s])
    tl = _texlist(t, [[t.buf(8), t.u32(0, 0xFFFF), 0] for _ in range(3)])
    return [tl, k % 3, (2, 0, 1)[k % 3]]


def njLoadTextureManageNum(t):
    t.ret = 'r0'
    k = _k('njLoadTextureManageNum')
    case = k % 3
    if case == 0:       # no texture system
        s = _systems(t, [_sys(1)])[0]
        m = _manage(t, [_mng(), _mng(texsys=s, count=1)])
        mng = 0
    elif case == 1:     # a texture of 0x100 bytes loaded
        s = _systems(t, [_sys(1, ts=0x100, typ=0x20002)])[0]
        m = _manage(t, [_mng(texsys=s, count=1)])
        mng = 0
    else:               # the 4-byte texture of a 0x200 format: the load goes past it
        s = _systems(t, [_sys(1, ts=4, typ=0x2000002)])[0]
        m = _manage(t, [_mng(texsys=s, count=1)])
        mng = 0
    _globals(t, m, [s])
    _kamui(t)
    return [mng, t.buf(0x200)]


def njEntryTextureManageNum(t):
    t.ret = 'r0'
    k = _k('njEntryTextureManageNum')
    case = k % 4
    G = 0x41
    sa = _systems(t, [_sys(G, count=1), _sys(0x42, count=1), _sys(-1)])
    if case == 0:       # palettised, the bank not there and no entry free
        m = _manage(t, [_mng(bank=3, texsys=sa[0], count=1), _mng(bank=3, texsys=sa[1], count=1)])
        gi, typ, bank = G, 0x500, 9
    elif case == 1:     # new: an entry and a system free
        m = _manage(t, [_mng(texsys=sa[0], count=1), _mng()])
        gi, typ, bank = 0x99, TYPE_TEX, 0
    elif case == 2:     # new, but no entry free
        m = _manage(t, [_mng(texsys=sa[0], count=1), _mng(texsys=sa[1], count=1)])
        gi, typ, bank = 0x99, TYPE_TEX, 0
    else:               # the texture is there already
        m = _manage(t, [_mng(texsys=sa[0], count=1), _mng()])
        gi, typ, bank = G, TYPE_TEX, 0
    _globals(t, m, sa)
    _kamui(t)
    tl = _texlist(t, [[t.buf(8), t.u32(0, 0xFFFF), 0], [t.buf(8), t.u32(0, 0xFFFF), 0]])
    return [tl, t.rng.choice((0, 1)), gi, bank, _pvrh_in(t, typ), t.buf(4)]


def njReleaseTextureLN(t):
    t.ret = 'r0'
    k = _k('njReleaseTextureLN')
    case = k % 4
    _state(t)
    s = _systems(t, [_sys(0x81, count=(0, 2, 1, 0)[case])])[0]
    m = _manage(t, [_mng(bank=2, texsys=(0 if case == 0 else s), count=(2, 2, 0, 1)[case], texflag=3)])[0]
    _globals(t, [m], [s])
    _kamui(t)
    return [m]


def njReleaseTexture(t):
    t.ret = 'r0'
    k = _k('njReleaseTexture')
    case = k % 4
    _state(t)
    s = _systems(t, [_sys(0x91, count=(1, 0, 1, 0)[case]), _sys(0x92, count=0)])
    m = _manage(t, [_mng(texsys=s[0], count=1), _mng(), _mng(texsys=s[0], count=1)])
    _globals(t, m, s)
    REG = 0x200000
    if case == 0:       # two registered entries, both released
        ents = [[t.buf(8), REG | 0x10, m[0]], [t.buf(8), 0x5, m[2]]]
    elif case == 1:     # two registered entries whose entries are free: the first is the one reported
        ents = [[t.buf(8), REG, m[1]], [t.buf(8), REG, m[1]]]
    elif case == 2:     # one released, which frees its system
        ents = [[t.buf(8), REG, m[0]], [t.buf(8), REG, m[2]]]
    else:               # none registered
        ents = [[t.buf(8), 0x3, 0], [t.buf(8), 0x4, 0]]
    _kamui(t)
    return [_texlist(t, ents)]


def ConvertUVnum(t):
    t.ret = 'r0'
    k = _k('ConvertUVnum')
    vals = (8, 16, 32, 64, 0x80, 0x100, 0x200, 0x400, 0, 24, 3, 2048)
    return [vals[k % len(vals)]]


def njSetTextureParamEx(t):
    k = _k('njSetTextureParamEx')
    typ = (TYPES_PAL + (TYPE_TEX,))[k % 9]
    w = (8, 16, 32, 64, 128, 256, 512, 1024, 24)[k % 9]
    h = (1024, 8, 2, 256, 4, 512, 16, 32, 128)[(k // 9 + k) % 9]
    fs = t.rng.getrandbits(32)
    ps = t.rng.getrandbits(32) & ~7
    sa = _systems(t, [_sys(1, typ=(typ << 16) | t.u32(0, 0xFFFF), w=w, h=h, fs=fs, ps=ps)])
    m = _manage(t, [_mng(bank=t.u32(0, 0x3FFFFFF), texsys=sa[0], texflag=0)])[0]
    return [m]


def njCheckFileName(t):
    k = _k('njCheckFileName')
    name, ext = (('abc.pvm', '.PVM'), ('Tex.PVR', '.PVM'), ('data', '.PVM'), ('x.abc', '.ABC'), ('TEX.PVM', '.PVM'))[k % 5]
    return [t.buf(64), t.bytes(name.encode() + b'\0'), t.bytes(ext.encode() + b'\0')]


def nj_upper_str(t):
    t.ret = 'r0'
    k = _k('nj_upper_str')
    s = (b'abc.Pvm-7', b'NO LOWER', b'', b'zZ9.a')[k % 4] + b'\0'
    return [t.bytes(s)]


# ---------------------------------------------------------------- the palettes

def njSetPaletteMode(t):
    k = _k('njSetPaletteMode')
    mode = (0, 1, 2, 6, 3, 7, 0xFFFFFFFF, 5)[k % 8]
    _kamui(t)
    return [mode]


def njSetPaletteData(t):
    k = _k('njSetPaletteData')
    t.poke32(PAL_BPP, (16, 32)[k % 2])
    _kamui(t)
    return [t.u32(0, 200), t.u32(0, 5), t.buf(0x40)]


# ---------------------------------------------------------------- the data loads

def njConvertSmallVQToMem(t):
    t.ret = 'r0'
    k = _k('njConvertSmallVQToMem')
    _kamui(t)
    mm = 0x80000000 if k % 5 == 4 else 0
    s = t.words([0x20002, 0, 0, 32, 32, 0x800, mm, t.buf(0x2000)])
    off, size = ((0, 0x80), (0, 0x200), (0x200, 0x100), (0x40, 0), (0x100, 0x400))[k % 5]
    return [s, t.buf(0x1000), off, size]


def njLoadTexturePart(t):
    t.ret = 'r0'
    k = _k('njLoadTexturePart')
    _kamui(t)
    case = k % 6
    if case == 0:       # nothing to load
        typ, ts, off, size = 0x20002, 0x100, 0, 3
    elif case == 1:     # a small VQ texture: converted
        typ, ts, off, size = 0x20003, 0x800, 0, 0x40
    elif case == 2:     # the 0x200 format: its 4 bytes first
        typ, ts, off, size = 0x2000002, 0x1000, 0x10, 0x20
    elif case == 3:     # past the end
        typ, ts, off, size = 0x20002, 0x40, 0x40, 0x20
    elif case == 4:     # the rest of the texture is shorter than the size
        typ, ts, off, size = 0x20002, 0x40, 0x20, 0x100
    else:               # the size is shorter than the rest
        typ, ts, off, size = 0x20002, 0x1000, 0, 0x40
    s = t.words([typ, 0, 0, 32, 32, ts, 0, t.buf(0x1000)])
    return [s, t.buf(0x1000), off, size]


def njGetTexSurfaceEx(t):
    t.ret = 'r0'
    k = _k('njGetTexSurfaceEx')
    _kamui(t, check=(0, 2)[k % 2], alloc=0)
    sa = _systems(t, [_sys(1, typ=0x20002)])
    m = _manage(t, [_mng(texsys=sa[0], count=1)])[0]
    return [m, _pvrh_in(t, TYPE_TEX, 16, 16)]


def njCreateTextureSurface(t):
    t.ret = 'r0'
    k = _k('njCreateTextureSurface')
    case = k % 8
    check = 2 if case == 0 else 0
    typ = 3 if case in (1, 2, 5, 7) else 2
    flags = 0x100 if case in (2, 4, 5) else 0
    alloc = {4: 3, 6: 1}.get(case, 0)           # the plain area's return
    svq = {5: 3, 7: 2}.get(case, 0)             # the small VQ area's return
    conf = 1 if case == 2 else 0                # kmtex_ConfirmSmallVQ's
    _kamui(t, check=check, alloc=alloc, conf=conf, svq=svq)
    t.poke32(FLAGS, flags)
    s = t.words([typ, 0, 0, 0, 0, 0x800, 0, t.buf(0x100)])
    return [s, t.u32(0, 64), t.u32(0, 64), t.u32(0, 9)]


def njGetTextureLevel(t):
    t.ret = 'r0'
    k = _k('njGetTextureLevel')
    v = (0, 1, 2, 4, 8, 16, 32, 64, 128, 256, 512, 1024, 3, 2048)[k % 14]
    x = t.u32(1, 9)
    if k % 2:
        return [v, v + x]
    return [v + x, v]


def njCheckAttrGlobalIndex(t):
    t.ret = 'r0'
    k = _k('njCheckAttrGlobalIndex')
    case = k % 7
    G = 0x31
    sa = _systems(t, [_sys(G, count=1), _sys(0x32, count=1)])
    # the texture before (continued) is entry 1; the free entry is 0 (so a new entry's index 0 is returned)
    prev = _mng(bank=3, texsys=sa[0], count=1, texflag=0x55)
    if case == 2:       # the entry's bank is not there, and no entry is free
        m = _manage(t, [_mng(texsys=sa[1], count=1), prev])
    elif case == 6:     # the continued texture's entry is entry 0 (the bank search finds index 0)
        m = _manage(t, [prev, _mng()])
    else:
        m = _manage(t, [_mng(), prev])
    _globals(t, m, sa)
    _kamui(t)
    gidx, bank = t.buf(4), t.buf(4)
    if case in (0, 1, 2, 6):   # continues the texture before it
        bk = 3 if case in (0, 6) else 5
        cur = [t.buf(8), 0x10000, (bk << 26) | t.u32(0, 0x3FFFFF)]
        tl = _texlist(t, [[t.buf(8), 0, m[0] if case == 6 else m[1]], cur])
        return [tl, 1, gidx, bank]
    if case == 3:              # globalIndex bit: its index is the texture's address
        ent = [t.buf(8), 0x800000, t.u32(0, M)]
    elif case == 4:            # palette bit: the low 26 bits
        ent = [t.buf(8), 0x1000000, (t.u32(0, 3) << 26) | t.u32(0, 0x3FFFFFF)]
    else:
        ent = [t.buf(8), 0, t.u32(0, M)]
    tl = _texlist(t, [[t.buf(8), 0, 0], ent])
    return [tl, 1, gidx, bank]

