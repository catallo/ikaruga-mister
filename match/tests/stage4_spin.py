"""tests for match/src/stage4_spin.c (tools/difftest.py; match/GUIDE.md says how they are written). The spin's work (0x44
bytes: its matrix, its angle) and its part's work (the owner pointer, with the owner's task header before the owner's work)
are built here. The draw calls (matrix, model) are shallow: each is noted with its arguments. The update's task end and the
make's task_create are recorders (_Calls), so the makes run as the game's code and take their paths by the 25 calls: the
task_create result is 0 on k % 5 == 4 (no memory)."""
import struct

from model import _Calls
from main import _addr

TASK_CREATE = 0x8C079314
TASK_END = 0x8C079474
DAT_200E14 = 0x8C200E14
SIGS = {
    'njPushMatrixEx': '', 'njPopMatrixEx': '', 'njSetMatrix': 'ip', 'obj_draw_parts': 'pi', 'njRotateY': 'ii',
    'njGetMatrix': 'p', 'task_end': 'p',
}
_CALLS = [0]


def _next():
    """which of the 25 calls this is (0 to 24, in order)"""
    _CALLS[0] += 1
    return (_CALLS[0] - 1) % 25


def _owner(t, dying):
    """an owner's work (0x44 bytes) with its task header before it (dying at +1); returns the work's address"""
    hdr = bytearray(0x18)
    hdr[1] = dying
    w = bytearray(t.rng.getrandbits(8) for _ in range(0x44))
    return t.bytes(bytes(hdr) + bytes(w)) + 0x18


def stage4_spin_parts_draw(t):
    """the part's work holds its owner's matrix pointer; the matrix and the twelve parts are shallow"""
    t.shallow = True
    t.ret = None
    owner = t.buf(0x44)
    return [t.bytes(struct.pack('<I', owner))]


def stage4_spin_parts_update(t):
    """the owner's header dying byte is 0 or 1 (k % 2): the part ends when it is 1"""
    t.ret = None
    k = _next()
    _Calls(t).replace(TASK_END, 'p')
    owner = _owner(t, k % 2)
    return [t.bytes(struct.pack('<I', owner))]


def stage4_spin_parts_make(t):
    """the part's task: none on k % 5 == 4 (no memory), else its work (its header level 0x81, the spin at +0)"""
    t.ret = None
    k = _next()
    arm = t.buf(0x18 + 4)
    _Calls(t).replace(TASK_CREATE, 'ppii>p', ret=0 if k % 5 == 4 else arm + 0x18)
    return [t.buf(0x44)]


def stage4_spin_draw(t):
    """the spin's draw: the angle plus the step (poked) turns the matrix; the matrix calls are shallow"""
    t.shallow = True
    t.ret = None
    t.poke32(DAT_200E14, t.rng.randint(-0x8000, 0x8000) & 0xFFFFFFFF)
    w = bytearray(t.rng.getrandbits(8) for _ in range(0x44))
    struct.pack_into('<i', w, 0x40, t.rng.randint(-0x8000, 0x8000))
    return [t.bytes(bytes(w))]


def stage4_spin_update(t):
    """the angle less 8, from any angle"""
    t.ret = None
    w = bytearray(t.rng.getrandbits(8) for _ in range(0x44))
    struct.pack_into('<i', w, 0x40, t.rng.randint(-0x80000000, 0x7FFFFFFF))
    return [t.bytes(bytes(w))]


def stage4_spin_make(t):
    """the spin's task: none on k % 5 == 4, else the work with its angle 0 and its parts made"""
    t.ret = None
    k = _next()
    arm = t.buf(0x18 + 0x44)
    _Calls(t).replace(TASK_CREATE, 'ppii>p', ret=0 if k % 5 == 4 else arm + 0x18)
    return []


def stage4_spin_make_jmp(t):
    """the thunk: the same as stage4_spin_make"""
    t.ret = None
    k = _next()
    arm = t.buf(0x18 + 0x44)
    _Calls(t).replace(TASK_CREATE, 'ppii>p', ret=0 if k % 5 == 4 else arm + 0x18)
    return []
