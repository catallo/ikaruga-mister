"""tests for match/src/nj_texload.c (tools/difftest.py; match/GUIDE.md says how they are written).

The texture manager's tables (the manage entries, the texture systems) are built in the test's memory and pointed at
by the program's globals (poked). njLoadTexturePart and njConvertSmallVQToMem (nj_texman.c) run as the game's code,
in both runs; only Kamui's kmyCopyToTexture, which writes the PVR's texture memory, is replaced by a recorder
(model.py's _Calls) that logs its arguments. Each call takes its case from the call's number (_k): the piece starts,
continues or ends a texture, runs past its end, or the entry has no texture system."""
import struct

from common import ARENA
from model import _Calls

M = 0xFFFFFFFF
TEXMAN, TEXMAN_N, TEXSYS, TEXSYS_N = 0x8C11EF48, 0x8C11EF4C, 0x8C11EF50, 0x8C11EF54
TEXERR = 0x8C11EF60                     # _nj_texerr_ (its texerr is at +8: 0x8C11EF68)
KM_COPY = 0x8C0353E0                    # kmyCopyToTexture (Kamui): replaced

SIGS = {'kmyCopyToTexture': 'ppii'}     # a faked callee's arguments (its code reads four: sigaudit)

COUNTS = {}

# the 16 cases, in turn: (the surface's Type, fSurfaceFlags, TextureSize, offset, size) for each texture kind
CASES = [
    (0x20002, 0, 0x400, 0, 0x100),              # 0: a twiddled texture, its first piece (starts it)
    (0x20002, 0, 0x400, 0x100, 0x100),          # 1: a piece in the middle (continues it)
    (0x20002, 0, 0x400, 0x3C0, 0x40),           # 2: the last piece (ends it, exactly at the texture's end)
    (0x20002, 0, 0x400, 0x400, 0x40),           # 3: a piece past the texture's end: error 8
    (0x20002, 0, 0x400, 0x102, 0x41),           # 4: an unaligned offset and size (both rounded down to 4)
    (0x20002, 0, 0x400, 0x40, 0),               # 5: nothing to load
    (0x2000002, 0, 0x100, 0, 0x80),            # 6: the 0x200 format, whose data starts 4 bytes in
    (0x20003, 0, 0x800, 0, 0x80),               # 7: a small VQ texture, the codebook's part
    (0x20003, 0x80000000, 0x800, 0x100, 0x400), # 8: a small VQ texture with mipmaps, across codebook and index
    (0x05000002, 0, 0x400, 0x40, 0x80),         # 9: an 8-bit palettised texture (the piece in the middle)
    (0x06000002, 0, 0x200, 0, 0x20),            # 10: a palettised texture of the other size, its first piece
    (0x20002, 0x40000000, 0x900, 0x800, 0x100), # 11: a VQ texture, its index part
    (0x20002, 0, 0x400, 0x200, 0x1000),         # 12: a piece that is longer than the rest of the texture
    (0x20002, 0, 0x80, 0x80, 0x40),             # 13: a piece that begins at the texture's end: error 8
    (0x20002, 0, 0x400, 0x0, 0x400),            # 14: the whole texture at once
    None,                                       # 15: a manage entry without a texture system: error 1 (not used)
]


def _k(name, n=25):
    """the number of this call of the routine's test, modulo n: the 25 calls take the cases in turn"""
    c = COUNTS.get(name, 0)
    COUNTS[name] = c + 1
    return c % n


def _kamui(t):
    """kmyCopyToTexture replaced by a recorder: its arguments are logged and it returns 0"""
    c = _Calls(t)
    c.cell = t.words([t.buf(0x6000)])
    c.replace(KM_COPY, 'ppii', 0, 1)
    return c


def _sys(ts, typ, w=32, h=32, fs=0, ps=0, count=1):
    """an NJS_TEXSYSTEM (0x28 bytes): globalIndex, the surface (Type, BitDepth, PixelFormat, nWidth, nHeight,
    TextureSize, fSurfaceFlags, pSurface), count"""
    return struct.pack('<10I', 1, typ & M, 0, 0, w, h, ts, fs, ps, count & M)


def _mng(texsys=0, count=0):
    """an NJS_TEXMANAGE (0x18 bytes): tspparam, texparam, bank, texsys, count, texflag"""
    return struct.pack('<6I', 0, 0, M, texsys, count & M, 0)


def _systems(t, syss):
    base = t.bytes(b''.join(syss))
    return [base + 0x28 * i for i in range(len(syss))]


def _manage(t, mngs):
    base = t.bytes(b''.join(mngs))
    return [base + 0x18 * i for i in range(len(mngs))]


def _globals(t, mng_addrs, sys_addrs):
    t.poke32(TEXMAN, mng_addrs[0])
    t.poke32(TEXMAN_N, len(mng_addrs))
    t.poke32(TEXSYS, sys_addrs[0] if sys_addrs else 0)
    t.poke32(TEXSYS_N, len(sys_addrs))


def njLoadTexturePartManageNum(t):
    t.ret = 'r0'
    k = _k('njLoadTexturePartManageNum')
    case = k % 16
    _kamui(t)
    if case == 15:
        # entry 1 has no texture system (entry 0 and 2 have one)
        s = _systems(t, [_sys(0x400, 0x20002)])[0]
        m = _manage(t, [_mng(texsys=s, count=1), _mng(), _mng(texsys=s, count=1)])
        mng, off, size = 1, 0, 0x40
    else:
        typ, fs, ts, off, size = CASES[case]
        s = _systems(t, [_sys(ts, typ, 32, 32, fs)])[0]
        m = _manage(t, [_mng(texsys=s, count=1), _mng(), _mng(texsys=s, count=1)])
        mng = (0, 2)[k % 2]                    # the entry with the texture (0 or 2)
    _globals(t, m, [s])
    return [mng, t.buf(0x1000), off, size]
