"""tests for match/src/nj_frame.c (tools/difftest.py; match/GUIDE.md says how they are written).

Kamui's routines are noted with their arguments (SIGS) or, where a result steers a path, replaced by recorders
(model.py's _Calls). kmGetSystemMetrics writes the metrics' word at 0x1A8 (past the reach of a recorder's put): a
small piece of code (_write_arg0) stores it. Each routine's path is chosen by the number of its call (_k)."""
import struct

from common import ARENA
from model import _Calls

M = 0xFFFFFFFF
PARAM, BUF = 0x8C11ECC8, 0x8C11ECCC
KM_CONFIG = 0x8C11ECEC
BLK_PP, BLK_A, BLK_B = 0x8C11EEE4, 0x8C11EEEC, 0x8C11EF0C
TMR_RENDER, TMR_START, PUNCH, DMA_REQ = 0x8C11EF2C, 0x8C11EF30, 0x8C11EF3C, 0x8C11EF40
DMA_VAL, DMA_MODE, DMA_DST, DMA_SRC, DMA_COUNT, TEX_DMA_ARG = 0x8C11EF8C, 0x8C11EF90, 0x8C11EF94, 0x8C11EF98, 0x8C11EF9C, 0x8C11EFA0
CALC_V, CALC_P, CALC_D = 0x8C11EB7C, 0x8C11EB80, 0x8C11EB84
START_FN, RENDER_FN = 0x8C0DA484, 0x8C0DA488
IN_FRAME, TEX_DMA_REQ = 0x8C0DA6F4, 0x8C0DA6F8
NPASSES, PASS_CUR, PASS_PTR, PASS_SIZES = 0x8C130E80, 0x8C130E84, 0x8C130E88, 0x8C130E8C
FN_GET_METRICS, FN_DMA_DONE_KM = 0x8C030660, 0x8C037C00
KM_QFDMA = 0x8C039B60               # kmyQueryFinishDMA
FN_CALL_DMA = 0x8C03ABE0

# the callees' signatures: 'i' an integer, 'p' a pointer, 'f' a float, '>i' what it returns
SIGS = {
    'kmyQueryFinishDMA': 'i>i', 'kmyGetDMAHANDLE': 'i>i', 'kmySetLocal32DMA': 'iiiii', 'kmyRequestDMA': 'i>i',
    'FUN_8c03abe0': 'ip', 'kmBeginScene': 'p', 'njBeginPass': '', 'njSetCH0DMAMode': 'i',
    'njSetCurrentContext': 'i', 'syTmrGetCount': '>i', 'njEndPass': '', 'kmRender': 'i>i', 'kmEndScene': 'b504',
    'kmySetTextureDMA': 'iiii', 'kmBeginPass': 'p', 'kmContinuePass': 'p', 'kmEndPass': 'p',
    'njSetPunchThroughMode': 'i', 'kmiSetDMAControl': 'ii', 'njStartDraw': '',
}

UNREACHED = {}

COUNTS = {}


def _k(name, n=25):
    c = COUNTS.get(name, 0)
    COUNTS[name] = c + 1
    return c % n


def _jump(t, addr, target):
    """the routine at addr becomes a jump to target (the same jump _Calls.replace writes)"""
    jump = struct.pack('<3H', 0xD001, 0x402B, 0x0009) + (b'\x09\x00' if addr % 4 == 0 else b'')
    for i, x in enumerate(jump + struct.pack('<I', target)):
        t.poke8(addr + i, x)


def _write_arg0(t, off, value):
    """code that stores a small value at (argument 0 + off) (off up to 0x1FF), for a callee whose pointer is in r4"""
    code = [0x6343]                                 # mov r4,r3
    while off > 0x7F:
        code.append(0x737F)                         # add #127,r3
        off -= 0x7F
    if off:
        code.append(0x7300 | off & 0xFF)            # add #off,r3
    code += [0xE200 | value & 0xFF, 0x2322, 0x000B, 0x0009]     # mov #value,r2; mov.l r2,@r3; rts; nop
    return t.bytes(struct.pack('<%dH' % len(code), *code))


def _blocks(t):
    """the two DMA blocks the pointers EEE4 and EEE8 name, each with its word 7 set (the frame's DMA reads it)"""
    t.poke32(BLK_PP, BLK_A)
    t.poke32(BLK_PP + 4, BLK_B)
    t.poke32(BLK_A + 0x1C, t.rng.getrandbits(32))
    t.poke32(BLK_B + 0x1C, t.rng.getrandbits(32))


# ---- nj_dma_done: the DMA's done callback keeps Kamui's result ----

def nj_dma_done(t):
    c = _Calls(t)
    c.replace(FN_DMA_DONE_KM, 'i', t.rng.randrange(0x7F), 1)
    return []


# ---- njStartDraw: the frame's first DMA, the scene, the first pass, the context ----

def njStartDraw(t):
    t.shallow = True
    k = _k('njStartDraw')
    r = t.rng
    c = _Calls(t)
    _blocks(t)
    t.poke32(IN_FRAME, k % 2)
    t.poke32(DMA_COUNT, (0, 0x40)[(k // 2) % 2] if k % 2 == 0 else (0x20, 0)[(k // 2) % 2])
    t.poke32(DMA_MODE, r.getrandbits(32))
    t.poke32(DMA_DST, r.getrandbits(32))
    t.poke32(DMA_SRC, r.getrandbits(32))
    t.poke32(TEX_DMA_REQ, r.getrandbits(32))
    t.poke32(START_FN, c.recorder('', 0, 7) if (k // 2) % 2 else 0)
    # the DMA wait: Kamui's finish test answers 0xFF (the loop ends) on some calls, 0 on the others
    c.replace(KM_QFDMA, 'i', 0xFF if k % 3 == 0 else 0, 9)
    _jump(t, FN_GET_METRICS, _write_arg0(t, 0x1A8, (k // 4) % 2))     # the metrics' word 0x1A8 (Reserved[0])
    t.poke32(TMR_START, r.getrandbits(32))
    return []


# ---- njRender: the pass's end, Kamui's render, the end of scene, the texture DMA ----

def njRender(t):
    t.shallow = True
    k = _k('njRender')
    r = t.rng
    c = _Calls(t)
    _blocks(t)
    t.poke32(DMA_COUNT, (0, 0x40)[k % 2])
    t.poke32(KM_CONFIG + 4, r.getrandbits(32) & ~0x20 | ((k // 2) % 2) * 0x20)
    t.poke32(IN_FRAME, 1)
    t.poke32(RENDER_FN, c.recorder('', 0, 8) if k % 2 else 0)
    t.poke32(DMA_REQ, r.getrandbits(32))
    t.poke32(TEX_DMA_ARG, r.getrandbits(32))
    t.poke32(DMA_SRC, r.getrandbits(32))
    t.ret = 'r0'
    return []


# ---- njBeginPass, njEndPass ----

def njBeginPass(t):
    t.shallow = True
    t.poke32(PASS_CUR, t.rng.getrandbits(32))
    return []


def njEndPass(t):
    """the pass count 0 to 4, the current pass 0 to 5: the loop runs for the passes after the current one"""
    t.shallow = True
    k = _k('njEndPass')
    npass = k % 5
    t.poke32(NPASSES, npass)
    t.poke32(PASS_CUR, (k * 7) % 6)
    t.poke32(PASS_PTR, t.rng.getrandbits(32))
    return []


# ---- njSetCH0DMAMode, njSetPunchThroughMode, njSetCurrentContext ----

def njSetCH0DMAMode(t):
    t.shallow = True
    return [(0, 1, 2)[_k('njSetCH0DMAMode') % 3]]


def njSetPunchThroughMode(t):
    """the buffer record's words 2 and 4 swap when the mode changes (the record is in the test's memory)"""
    k = _k('njSetPunchThroughMode')
    r = t.rng
    rec = t.words([r.getrandbits(32) for _ in range(6)])
    t.poke32(BUF, rec)
    t.poke32(PUNCH, k % 2)
    return [k % 2 if k % 3 else 1 - (k % 2)]


def njSetCurrentContext(t):
    return [_k('njSetCurrentContext') % 6]
