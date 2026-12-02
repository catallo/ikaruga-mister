"""tests for match/src/nj_tex2.c (tools/difftest.py; match/GUIDE.md says how they are written). The size tables and the
texture state are the program's own (njCalcTextureSize2 reads its tables; the state is a buffer poked into nj_tex_state).
njReLoadTextureLodNumG's callees, the search and the loader, are replaced by recorders (model.py's _Calls) whose results
the call's number chooses (found, not found, loaded or not); the texture release routines run shallow (Kamui)."""
import struct

from model import _Calls

M = 0xFFFFFFFF
NJ_TEX_STATE, TEXMAN, TEXERR = 0x8C11ECC8, 0x8C11EF48, 0x8C11EF60
NJ_SEARCH, NJ_LN = 0x8C05C30C, 0x8C05A7DC       # njSearchTexManage, njReLoadTextureLodLN

COUNTS = {}

# every texture type the size routine knows, and two it does not
TYPES = (0x100, 0xD00, 0x900, 0xB00, 0x200, 0x1200, 0x1000, 0x400, 0x1100, 0x500, 0x600, 0x700, 0x800,
         0x300, 0x1300, 0x1400, 0x1500, 0x1600, 0x0, 0x4300)

SIGS = {'njReleaseTextureAll': '', 'njReleaseTextureLN': 'p>i'}


def _k(name, n=25):
    c = COUNTS.get(name, 0)
    COUNTS[name] = c + 1
    return c % n


def _state(t):
    """the texture state (0x40 bytes of junk: its TSP word at +8 and its texture list at +0x28)"""
    st = t.buf(0x40)
    t.poke32(NJ_TEX_STATE, st)
    return st


def njCalcTextureSize2(t):
    t.ret = 'r0'
    k = _k('njCalcTextureSize2')
    typ = TYPES[k % len(TYPES)]
    if k % 7 == 3:
        w, h = t.rng.randrange(1, 2048), t.rng.randrange(1, 2048)     # a size that is no level (no table entry)
    else:
        w, h = 1 << t.rng.randrange(0, 11), 1 << t.rng.randrange(0, 11)
    return [t.bytes(struct.pack('<IHH', typ, w, h))]


def njTextureClampMode(t):
    _state(t)
    return [t.rng.choice((0, 0x8000, 0x10000, 0x18000, t.u32(0, M)))]


def njGetCurrentTexList(t):
    t.ret = 'r0'
    _state(t)
    return []


def njExitTexture(t):
    t.shallow = True
    return []


def njReleaseTextureManageNum(t):
    t.ret = 'r0'
    t.shallow = True
    n = _k('njReleaseTextureManageNum') % 4
    t.poke32(TEXMAN, t.buf(24 * 4))
    return [n]


def njReLoadTextureLodNumG(t):
    t.ret = 'r0'
    k = _k('njReLoadTextureLodNumG')
    c = _Calls(t)
    miss = k % 5 in (0, 4)
    c.replace(NJ_SEARCH, 'i', M if miss else k % 4, tag=1)
    c.replace(NJ_LN, 'ppi', (M, 0, 1)[(k // 5) % 3] if k % 5 == 2 else (0 if k % 5 == 1 else 1), tag=2)
    t.poke32(TEXMAN, t.buf(24 * 4))
    return [t.u32(0, M), t.buf(16), t.u32(0, 7)]
