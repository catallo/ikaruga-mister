"""tests for match/src/spread.c (tools/difftest.py; match/GUIDE.md says how they are written). A piece's record (0x40
bytes) and an emitter's work (0x4C bytes, its task header before it) are built here. The piece's part (part_c_make), the
polar maths, task_create and task_end run for real."""
import struct

from model import _Calls

DAT_DIFF = 0x8C174E18
NJ_PUSH, NJ_POP, NJ_UNIT = 0x8C05A460, 0x8C05A2DC, 0x8C05D20C
SIGS = {}


def _matrix(t):
    """the matrix stack and the unit matrix are noted, not run (the polar maths reads the matrix: it is the same in both runs)"""
    _Calls(t).replace(NJ_PUSH, '')
    _Calls(t).replace(NJ_POP, '')
    _Calls(t).replace(NJ_UNIT, 'i')
_CALLS = [0]


def _next():
    """which of the 25 calls this is (0 to 24, in order)"""
    _CALLS[0] += 1
    return (_CALLS[0] - 1) % 25


def _rec(t, k, ang=None, flag=None):
    """a piece's record (0x40 bytes): its place, its angle, its speed and the flag at +0x3F"""
    b = bytearray(t.rng.getrandbits(8) for _ in range(0x40))
    struct.pack_into('<3f', b, 0, t.rng.uniform(-30, 30), t.rng.uniform(-40, 40), 0.0)
    if ang is None:
        ang = t.rng.randint(-0x8000, 0x7FFF)
    struct.pack_into('<i', b, 0x10, ang)
    struct.pack_into('<2f', b, 0x18, t.rng.uniform(-1, 1), t.rng.uniform(-1, 1))
    b[0x38] = k % 2
    b[0x3F] = (k // 2) % 2 if flag is None else flag
    return t.bytes(bytes(b))


# -- spread_piece_make -----------------------------------------------------------------------------------------------
def spread_piece_make(t):
    t.ret = 'r0'
    k = _next()
    return [_rec(t, k)]


# -- spread_piece_spawn ----------------------------------------------------------------------------------------------
def spread_piece_spawn(t):
    t.ret = 'r0'
    k = _next()
    t.poke8(DAT_DIFF, (0, 0, 1, 2)[k % 4])
    _matrix(t)
    # an angle one unit short of a multiple of 0x200 from the half turn: less 0x7FFF lands on the multiple (a table step)
    ang = None
    if k % 4 == 3:
        ang = ((0x8000 + 0x200 * t.rng.randint(0, 0x7F) + 0x1FF) & 0xFFFF)
        ang = ang - 0x10000 if ang >= 0x8000 else ang
    return [_rec(t, k, ang=ang, flag=(k // 3) % 2)]


# -- spread_emit_update ----------------------------------------------------------------------------------------------
def _emit(t, state, counter, index, base=0x2800):
    """an emitter's work (0x4C bytes) with its task header (0x18 bytes) before it: returns the work's address"""
    hdr = bytearray(0x18)
    addr = t.bytes(bytes(hdr))
    b = bytearray(t.rng.getrandbits(8) for _ in range(0x4C))
    b[0] = state
    struct.pack_into('<H', b, 0x44, counter)
    struct.pack_into('<H', b, 0x46, index)
    struct.pack_into('<i', b, 0x48, base)
    t.bytes(bytes(b))
    return addr + 0x18


def spread_emit_update(t):
    t.ret = None
    k = _next()
    if k % 5 == 0:
        state, counter = 0, (199, 200, 150)[(k // 5) % 3]
    elif k % 5 == 1:
        state, counter = 0, 0xFFFF
    elif k % 5 == 2:
        state, counter = 1, 0
    elif k % 5 == 3:
        state, counter = 1, 1 + k % 7
    else:
        state, counter = 2, k % 4
    index = 62 if k % 9 == 8 else (k * 7) % 63
    if k % 6 == 0:
        index = 0
    _matrix(t)
    base = t.rng.randint(-0x8000, 0x8000) & 0xFFFFFFFF
    base = base - (1 << 32) if base >= (1 << 31) else base
    return [_emit(t, state, counter, index, base)]


# -- spread_emit_make ------------------------------------------------------------------------------------------------
def spread_emit_make(t):
    t.ret = 'r0'
    k = _next()
    return [_rec(t, k)]
