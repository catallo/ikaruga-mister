"""tests for match/src/orbit_ring.c (tools/difftest.py; match/GUIDE.md says how they are written)"""
import struct

from common import ARENA
from model import _Calls

STAGE_POS = 0x8C1E7D64             # stage_state_q +0x40
TASK_CREATE = 0x8C079314
SPOKE_MAKE = 0x8C09419C            # FUN_8c09419c: makes a spoke object (not named)

SIGS = {
    'task_end': 'p', 'rand16': '>i', 'njPushMatrixEx': '', 'njPopMatrixEx': '', 'FUN_8c09419c': '-i>p',
    'task_create': 'ppii>p',
}


def _ring(t, state=None, mode=None, dead=False, turn=None, height=None):
    """a ring's work (0x40 bytes) with its task header (0x18) before it: its fields from random values; the header's
    dying byte is 1 when dead"""
    f = t.rng.uniform
    b = bytearray(0x40)
    struct.pack_into('<BBH', b, 0, state if state is not None else t.u32(0, 4),
                     mode if mode is not None else t.u32(0, 1), t.u32(0, 3))
    struct.pack_into('<i', b, 4, turn if turn is not None else t.rng.randint(0, 0xFFFF))
    struct.pack_into('<3f', b, 8, f(-30, 30), f(-40, 40), f(-3, 3))
    struct.pack_into('<f', b, 0x14, height if height is not None else
                     t.rng.choice((25.0, 33.9, 34.0, 26.0, 39.9, 40.0, 41.0, f(20, 45))))
    struct.pack_into('<f', b, 0x18, t.rng.choice((0.0, 0.1, 1.0, f(0, 0.5))))
    struct.pack_into('<ii', b, 0x1C, t.rng.getrandbits(16), t.rng.choice((0x80, 0x100, 0x200, 0x1FC)))
    struct.pack_into('<3f', b, 0x24, f(-30, 30), f(-40, 40), f(-3, 3))
    struct.pack_into('<3f', b, 0x30, f(-30, 30), f(-40, 40), f(-3, 3))
    struct.pack_into('<f', b, 0x3C, t.rng.choice((0.0, 0.25, 0.49, 0.5, f(0, 0.4))))
    addr = t.bytes(bytes(0x18) + bytes(b)) + 0x18
    t.mem[addr - ARENA - 0x17] = 1 if dead else 0
    return addr


def _spoke(t, ring, angle=None):
    """a spoke object (0x80 bytes: its place, its delta, its update, and +0x78 its work, 0x0C bytes: the state, the
    slot, the ring, the angle). Returns the object's address."""
    part = t.buf(0x80)
    spoke = t.buf(0x0C)
    o = part - ARENA
    struct.pack_into('<I', t.mem, o + 0x78, spoke)
    struct.pack_into('<3f', t.mem, o + 4, t.rng.uniform(-30, 30), t.rng.uniform(-40, 40), t.rng.uniform(-3, 3))
    struct.pack_into('<3f', t.mem, o + 0x10, t.rng.uniform(-1, 1), t.rng.uniform(-1, 1), t.rng.uniform(-1, 1))
    s = spoke - ARENA
    struct.pack_into('<BB', t.mem, s, t.u32(0, 1), t.u32(0, 255))
    struct.pack_into('<Ii', t.mem, s + 4, ring, angle if angle is not None else t.rng.randint(0, 0xFFFF))
    return part


# the state is a byte: the switch's test for a state below 0 (cmp/pz) after "above 4" is never true
UNREACHED = {'orbit_ring_update': 'the state is an unsigned byte: the switch tests it for < 0 after > 4: never true'}


def orbit_ring_update(t):
    t.ret = None
    if t.u32(0, 1) == 0:
        t.pokef(STAGE_POS, t.rng.choice((3000.0, 3500.0, 3501.0, 3800.0, 3801.0, 4000.0)))
    else:
        t.pokef(STAGE_POS, t.rng.choice((0.0, 3500.0, 3801.0)))
    r = t.u32(0, 9)
    if r < 4:                                   # turning in: the turn at or past 0x8000 after 0x140
        state, mode = 0, t.u32(0, 1)
        turn = t.rng.choice((0x7EC0, 0x7EC0, 0x7EBF, 0x3FFF))
    elif r < 8:                                 # the ring goes to its end: turn 0x4000 and 0x8000 edges
        state, mode = 1, t.u32(0, 3) != 0 and 1 or 0
        turn = t.rng.choice((0x7EE0, 0x7EE0, 0x7EDF, 0x4000, 0x4000, 0x3FFF, 0x4001))
    else:
        state, mode = t.rng.choice((2, 2, 2, 3, 3, 4, 5)), t.u32(0, 1)
        turn = t.rng.choice((0x7FFF, 0x8000, 0x4000, 0x0, 0x3FFF))
    height = t.rng.choice((26.0, 26.0, 26.0, 25.5, 33.9, 34.0, 40.0, 40.5, 90.0, 89.5))
    if state in (2, 3) and t.u32(0, 1):
        height = 26.0                                   # exactly on the 26 edge: not above it
    return [_ring(t, state=state, mode=mode, turn=turn, height=height)]


def orbit_ring_create(t):
    t.ret = 'r0'
    c = _Calls(t)
    o = t.buf(0x40)
    if t.u32(0, 4) == 0:
        c.replace(TASK_CREATE, 'ppii', ret=0, tag=1)
        c.replace(SPOKE_MAKE, '-i', ret=0, tag=2, mem=((0, 6, 0, 4),))
    else:
        c.replace(TASK_CREATE, 'ppii', ret=o, tag=1)
        c.replace(SPOKE_MAKE, '-i', ret=_spoke(t, o), tag=2, mem=((0, 6, 0, 4),))
    return [t.floats(9, -100.0, 100.0)]


def orbit_ring_spoke_make(t):
    c = _Calls(t)
    o = _ring(t)
    if t.u32(0, 4) == 0:
        c.replace(SPOKE_MAKE, '-i', ret=0, tag=2, mem=((0, 6, 0, 4),))
    else:
        c.replace(SPOKE_MAKE, '-i', ret=_spoke(t, o), tag=2, mem=((0, 6, 0, 4),))
    return [o, t.rng.randint(0, 0xFFFF), t.u32(0, 1), t.u32(0, 11)]


def orbit_ring_spoke_update(t):
    o = _ring(t, dead=t.u32(0, 3) == 0)
    return [_spoke(t, o)]


def orbit_ring_spoke_place(t):
    return [_spoke(t, _ring(t))]
