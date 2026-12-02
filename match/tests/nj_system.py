"""tests for match/src/nj_system.c (tools/difftest.py; match/GUIDE.md says how they are written).

Kamui's routines (km*) are noted with their arguments (SIGS) where the routine only passes them on, and replaced by
recorders (model.py's _Calls) where a result steers the path or the call writes through a pointer (the work area's
sizes, the metrics). Ninja's own small routines are noted too. The routines that only store things run deep.
Each routine's path is chosen by the number of its call (_k), so the 25 calls take the cases in turn."""
import struct

from common import ARENA
from model import _Calls

M = 0xFFFFFFFF
SCREEN, CLIP = 0x8C11EB08, 0x8C11EB38
DISPLAY_MODE, FRAME_MODE, WAITVSYNC = 0x8C11EB60, 0x8C11EB64, 0x8C11EB68
NJ_FLAGS, FRAME_W, FRAME_H = 0x8C11EB6C, 0x8C11EB70, 0x8C11EB74
VBUF, CALC_V, CALC_P, DRAW_P = 0x8C11EB78, 0x8C11EB7C, 0x8C11EB80, 0x8C11EB84
ATTR_AND, ATTR_OR, MATERIAL = 0x8C11EB88, 0x8C11EB8C, 0x8C11EB90
PAL_EXT, CONTEXTS, KM_CONFIG = 0x8C11EBA4, 0x8C11EBA8, 0x8C11ECEC
PARAM, BUF = 0x8C11ECC8, 0x8C11ECCC
BLK_PP, BLK_A = 0x8C11EEE4, 0x8C11EEEC
TMR_RENDER, TMR_START, PUNCH, DMA_REQ, TINY, TEX_CALC = 0x8C11EF2C, 0x8C11EF30, 0x8C11EF3C, 0x8C11EF40, 0x8C11EF44, 0x8C11EF80
DMA_VAL, DMA_MODE, DMA_DST, DMA_SRC, DMA_COUNT, TEX_DMA_ARG, FRAME_BPP = 0x8C11EF8C, 0x8C11EF90, 0x8C11EF94, 0x8C11EF98, 0x8C11EF9C, 0x8C11EFA0, 0x8C11EFA4
EOR_FN, EOV_FN, START_FN, RENDER_FN, HSYNC_FN = 0x8C0DA47C, 0x8C0DA480, 0x8C0DA484, 0x8C0DA488, 0x8C0DA48C
GO_TO_LOOP, INITED, IN_FRAME = 0x8C0DA6EC, 0x8C0DA6F0, 0x8C0DA6F4
VIDEO_FLAG, VIDEO_KIND, ROM_MAT_A, ROM_MAT_B = 0x8C0D8224, 0x8C0D8230, 0x8C0D7874, 0x8C0D7934
FUN_VIDEO, FUN_WRAP = 0x8C02A512, 0x8C030580
KMU = 0x8C03C460                    # kmuCalculateKamuiWorkareaSize

# the Kamui and Ninja callees' signatures: 'i' an integer, 'p' a pointer, 'f' a float, 'bN' N bytes at a pointer
SIGS = {
    'kmInitDevice': 'i', 'kmResetRenderer': '', 'kmBlankScreen': 'i', 'kmSetBorderColor': 'i',
    'kmSetDisplayMode': 'ipii', 'kmSetPALEXTCallback': 'pi', 'kmSetEORCallback': 'pi',
    'kmSetEndOfVertexCallback': 'pi', 'kmSetHSyncCallback': 'pi', 'kmSetHSyncLine': 'i',
    'kmSetWaitVsyncCount': 'i', 'kmyWaitVBlank': 'i', 'kmSetSystemConfiguration': 'b504',
    'kmSetCullingRegister': 'f', 'njStopDisplay': '', 'njInitGlobal2': '', 'njSetWaitVsyncCount': 'i',
    'njSetBorderColor': 'i', 'njCalcTexture': 'i>i', 'njSetCurrentContext': 'i', 'njInitContext': 'p',
    'njInitGlobal': '', 'njSetEORCallback': 'p', 'njFogMode': 'i', 'njStartDraw': '',
}

# what the routines that are not run leave out (none expected)
UNREACHED = {}

COUNTS = {}


def _k(name, n=25):
    """the number of this call of the routine's test, modulo n"""
    c = COUNTS.get(name, 0)
    COUNTS[name] = c + 1
    return c % n


def _jump(t, addr, target):
    """the routine at addr becomes a jump to target (the code _Calls.replace writes, for a given address)"""
    jump = struct.pack('<3H', 0xD001, 0x402B, 0x0009) + (b'\x09\x00' if addr % 4 == 0 else b'')
    for i, x in enumerate(jump + struct.pack('<I', target)):
        t.poke8(addr + i, x)


def _vbinfo(t, npass, sizes, presort, vb, nvbsize, texmem, nowait, ntex, nvq):
    """an NJS_VERTEXBUFFER_INFO: its header and eight pass records (bPreSort, then five sizes; sizes may be negative)"""
    b = struct.pack('<7I', vb & M, nvbsize & M, texmem & M, nowait & M, npass & M, ntex & M, nvq & M)
    for i in range(8):
        if i < npass:
            b += struct.pack('<I5i', presort[i] & M, *sizes[i])
        else:
            b += struct.pack('<I5i', 0, 0, 0, 0, 0, 0)
    return t.bytes(b)


def _kmu_words(ntex, nvq, out):
    """the work area Kamui gives back: the request's words as the routine set them, and its result (word 13)"""
    return [2, 2, ntex, 0, 0, 0, 0, 0, 0, 0, nvq, 0, 0, out]


# ---- njInitSystem: the display mode, the frame, the callbacks ----

SWITCH_BITS = (0x00000, 0x20000, 0x40000, 0x60000, 0x80000, 0xA0000)


def njInitSystem(t):
    """the mode's bits 17-19 (the switch: its five cases and a sixth), 5 and 6 (the size: six combinations with
    bit 6 set, then two with it clear), 30 and 31 (the video kind's tests), 4 and 16; the video kind (FUN_8c02a512)
    is a recorder returning its case; the frame 0 to 6. The first 14 calls take the combinations in turn."""
    t.shallow = True
    k = _k('njInitSystem')
    r = t.rng
    c = _Calls(t)
    if k < 12:
        b56 = 0x60 if k < 6 else 0x40
        sw = SWITCH_BITS[k % 6]
    elif k < 14:
        b56 = (0x20, 0x00)[k - 12]
        sw = SWITCH_BITS[(k * 5) % 6]
    else:
        b56 = (0x00, 0x20, 0x40, 0x60)[k % 4]
        sw = SWITCH_BITS[k % 6]
    mode = r.getrandbits(32)
    mode = (mode & ~0xE0000 & ~0x60) | sw | b56
    if k < 14:
        # bit 31 clear: the video kind decides only whether the mode bits 30 and 0-1 are right; kind 3 (other)
        # and kind 2 (with bit 30) let the routine go on with the mode as it is
        sel = k % 2
        kind = 3 if sel == 0 else 2
        mode = mode & 0x7FFFFFFF & ~0x40000000 | (0x40000000 if sel else 0)
    else:
        # bit 31 set (the kind rewrites bits 6 and 2-3): the rest of the calls take every kind
        sel = 2 if k % 2 == 0 else k % 2 - 1
        kind = (k // 2) % 4
        if sel == 2:
            mode |= 0x80000000
        else:
            mode = (mode & 0x7FFFFFFF & ~0x40000000) | (0x40000000 if sel else 0)
    mode = (mode | 0x10) if k % 2 else (mode & ~0x10)
    mode = (mode | 0x10000) if (k // 2) % 2 else (mode & ~0x10000)
    c.replace(FUN_VIDEO, '', kind, 1)
    t.poke32(INITED, k % 2)
    t.ret = 'r0'
    return [mode, (k * 3) % 7, r.getrandbits(32)]


# ---- njCalcVertexBufferSize: the bytes the passes and the work area need ----

def njCalcVertexBufferSize(t):
    k = _k('njCalcVertexBufferSize')
    r = t.rng
    npass = k % 9
    sizes = [tuple(r.choice((r.randrange(-40, 0), r.randrange(0, 4000))) for _ in range(5)) for _ in range(8)]
    c = _Calls(t)
    out = r.randrange(0, 0x3000)
    c.replace(KMU, 'b44', 0, 2, put=[(0, _kmu_words(r.randrange(4), r.randrange(4), out))])
    pvb = _vbinfo(t, npass, sizes, [r.getrandbits(1) for _ in range(8)], t.buf(0x40), 0x100000,
                  0x1000, 0, r.randrange(4), r.randrange(4))
    t.ret = 'r0'
    return [pvb]


# ---- njInitVertexBufferEx: the Kamui configuration and the passes ----

def njInitVertexBufferEx(t):
    t.shallow = True
    k = _k('njInitVertexBufferEx')
    r = t.rng
    npass = k % 9
    sizes = [tuple(r.choice((r.randrange(-40, 0), r.randrange(0, 4000))) for _ in range(5)) for _ in range(8)]
    c = _Calls(t)
    out = r.randrange(0, 0x3000)
    c.replace(KMU, 'b44', 0, 2, put=[(0, _kmu_words(r.randrange(4), r.randrange(4), out))])
    nowait = k % 2
    nvbsize = (0x10, 0x100000, 0x20000, 0x300000)[(k // 2) % 4]
    if k % 5 == 4:
        nvbsize = (out + 0x1F) & ~0x1F          # the space is exactly the work area: not negative, zero
    # the size table holds junk before the call (the routine writes it: a stray write must show)
    t.poke32(0x8C130E8C, 0)
    for i in range(40):
        t.poke32(0x8C130E8C + 4 * i, r.getrandbits(32))
    pvb = _vbinfo(t, npass, sizes, [r.getrandbits(1) for _ in range(8)], t.buf(0x40), nvbsize,
                  r.randrange(0x4000), nowait, r.randrange(4), r.randrange(4))
    t.ret = None
    return [pvb]


# ---- njInit3D: the vertex buffer and the constant attributes and material ----

def njInit3D(t):
    return [t.buf(0x40), t.u32(0, 0x1000)]


# ---- njSetEORCallback, njFogDisable, njClipZ ----

def njSetEORCallback(t):
    return [t.u32(0, M)]


def njFogDisable(t):
    """njFogMode's (the parameter block's word 2) runs too"""
    words = [t.rng.getrandbits(32) for _ in range(12)]
    t.poke32(PARAM, t.words(words))
    return []


CLIP_N = (-0.5, -2.0, -70000.0, -40000.0, -1.0, -65535.0, -1.5, -30000.0)


def njClipZ(t):
    k = _k('njClipZ')
    n = CLIP_N[k % len(CLIP_N)]
    f = CLIP_N[(k * 3 + 1) % len(CLIP_N)]
    return [t.f(n, n), t.f(f, f)]


# ---- njSetBorderColor, njStopDisplay, njSetWaitVsyncCount ----

def njSetBorderColor(t):
    t.shallow = True
    return [t.u32(0, M)]


def njStopDisplay(t):
    t.shallow = True
    return []


def njSetWaitVsyncCount(t):
    t.shallow = True
    return [t.u32(0, 0xFFFF)]


# ---- njInitGlobal, njInitGlobal2, njInitContext ----

def njInitGlobal(t):
    """the screen, clip, contexts and matrix stacks are set; kmSetCullingRegister gets 0.01 (its recorder notes it)"""
    c = _Calls(t)
    # the words just past each matrix stack hold junk before the call (a copy that runs past its end must show)
    for base in (0x8C130A00, 0x8C130B20):
        for i in range(48, 52):
            t.poke32(base + 4 * i, t.rng.getrandbits(32))
    c.replace(0x8C033700, 'f', 0, 1)
    t.poke32(NJ_FLAGS, t.rng.getrandbits(32))
    return []


def njInitGlobal2(t):
    t.pokef(FRAME_W, t.rng.uniform(1.0, 1000.0))
    t.pokef(FRAME_H, t.rng.uniform(1.0, 1000.0))
    t.pokef(SCREEN + 0x28, t.rng.uniform(1.0, 1000.0))
    t.pokef(SCREEN + 0x2C, t.rng.uniform(1.0, 1000.0))
    return []


def njInitContext(t):
    return [t.buf(0x2C)]


# ---- nj_video_kind, the callbacks, njPalExtCallbackFunc, njFogMode, njCalcTexture ----

def nj_video_kind(t):
    k = _k('nj_video_kind')
    t.poke32(VIDEO_FLAG, (1, 0, 1, 2)[k % 4])
    t.poke32(VIDEO_KIND, t.rng.getrandbits(32))
    t.ret = 'r0'
    return []


def _callback(t, addr, tag):
    """the callback pointer at addr: a recorder (run and noted), or 0 (no callback)"""
    k = _k('callback%d' % tag)
    if k % 2:
        c = _Calls(t)
        t.poke32(addr, c.recorder('', 0, tag))
    else:
        t.poke32(addr, 0)
    return []


def njEORCallback(t):
    return _callback(t, EOR_FN, 3)


def njEOVCallback(t):
    return _callback(t, EOV_FN, 4)


def njHSyncCallback(t):
    return _callback(t, HSYNC_FN, 5)


def njPalExtCallbackFunc(t):
    t.poke32(PAL_EXT, t.rng.getrandbits(32))
    return [t.buf(8)]


def njFogMode(t):
    t.poke32(PARAM, t.words([t.rng.getrandbits(32) for _ in range(12)]))
    return [t.rng.getrandbits(32)]


def njCalcTexture(t):
    """Kamui's work-area sizes (FUN_8c030580 writes them through its two pointers: recorded here)"""
    k = _k('njCalcTexture')
    r = t.rng
    c = _Calls(t)
    c.replace(FUN_WRAP, '--', 0, 6, put=[(0, [r.getrandbits(16)]), (1, [r.getrandbits(16)])])
    t.poke32(TEX_CALC, r.getrandbits(32))
    t.ret = 'r0'
    return [k % 4]
