"""tests for match/src/boss2_drop.c (tools/difftest.py; match/GUIDE.md says how they are written). The drop's
far piece is a Boss2Far work (its make, its header before it); its callees (part_a_make, area_probe, the spawn, the
far piece's make) are recorders (_Calls) that note their arguments and give back what the test chooses; the drop's
step gets a part_a work (PartA) whose owner is a made task with its header (dying byte) before it."""
import struct

from common import ARENA
from model import _Calls

PART_A_MAKE = 0x8C093ED4
AREA_PROBE = 0x8C08B1E4
FAR_MAKE = 0x8C0AB3E0
DROP_SPAWN = 0x8C0AB584
SIGS = {
    'part_a_make': 'pi>p', 'area_probe': 'p>i', 'boss2_far_make': 'pi>p', 'boss2_drop_spawn': 'pp',
}
_CALLS = [0]


def _next():
    """which of the 25 calls this is"""
    _CALLS[0] += 1
    return _CALLS[0] % 25


def _owner(t, dying):
    """a task's work with its 0x18-byte header before it: its dying byte set"""
    b = bytearray(t.rng.getrandbits(8) for _ in range(0x18 + 0x40))
    b[1] = dying
    return t.bytes(bytes(b)) + 0x18


def _child(t, state, dying, vel, y, culled, flags, owner=None):
    """a drop's part_a work (0x7C bytes, its header before it), its room (4 bytes) holding its owner's pointer:
    the fields set, the rest junk. Returns its address."""
    b = bytearray(t.rng.getrandbits(8) for _ in range(0x18 + 0x7C + 0x20))
    o = 0x18
    struct.pack_into('<3f', b, o + 4, t.rng.uniform(-30, 30), y, t.rng.uniform(-30, 30))
    struct.pack_into('<3f', b, o + 0x10, *vel)
    b[o] = culled
    b[o + 0x68] = state
    b[o + 0x69] = flags
    base = t.bytes(bytes(b))
    own = owner if owner is not None else _owner(t, dying)
    room = t.words([own])
    struct.pack_into('<I', t.mem, base - ARENA + o + 0x78, room)
    return base + o


# -- boss2_drop_child -----------------------------------------------------------------------------------------
# (state, owner dying, vel.x, y, culled, area probe, flags) for the 25 calls
CHILD_CASES = [
    (0, 1, 0.5, 20.0, 0, 0, 3), (0, 0, 0.1, 20.0, 0, 0, 3), (0, 0, 0.5, 20.0, 0, 0, 3),
    (0, 0, -0.1, 20.0, 0, 0, 3), (0, 0, -0.5, 20.0, 0, 0, 3), (0, 0, 0.0, 20.0, 0, 0, 3),
    (1, 0, 0.2, 20.0, 0, 0, 3), (2, 0, 0.2, 10.0, 1, 0, 2), (2, 0, 0.2, 10.0, 0, 1, 2),
    (2, 0, 0.2, 10.0, 0, 0, 2), (2, 0, 0.2, 50.0, 1, 0, 2), (2, 0, 0.2, 50.0, 0, 1, 0),
    (0, 0, 'EQ', 20.0, 0, 0, 3), (4, 0, 0.2, 10.0, 0, 0, 2), (5, 0, 0.2, 10.0, 1, 1, 0),
    (0, 0, -0.1, 80.0, 1, 0, 3), (0, 0, 0.1, 20.0, 1, 0, 3), (1, 0, 0.2, 40.0, 1, 0, 2),
    (2, 0, -0.2, 10.0, 1, 0, 2), (2, 0, 0.0, 30.0, 1, 0, 2), (0, 0, 0.3, 20.0, 0, 0, 1),
    (0, 0, -0.3, 20.0, 0, 0, 1), (2, 0, 0.1, 10.0, 0, 0, 0), (1, 0, -0.3, 9.0, 1, 0, 2),
    (0, 0, 0.0, 5.0, 1, 0, 2),
]
EQ_NEG = -0.1900000125169754   # vel.x + 0.04 is exactly -0.15 in single precision (the clamp's edge)



def boss2_drop_child(t):
    t.ret = 'r0'
    k = _next() - 1
    state, dying, vx, y, culled, probe, flags = CHILD_CASES[k]
    if vx == 'EQ':
        vx = EQ_NEG
    c = _Calls(t)
    c.replace(AREA_PROBE, 'p>i', ret=probe)
    return [_child(t, state, dying, (vx, t.rng.uniform(-1, 1), 0.0), y, culled, flags)]


# -- boss2_drop_spawn -----------------------------------------------------------------------------------------
def boss2_drop_spawn(t):
    t.ret = None
    k = _next() - 1
    arm = _child(t, 0, 0, (0.0, 0.0, 0.0), 0.0, 0, 3)
    c = _Calls(t)
    c.replace(PART_A_MAKE, 'pi>p', ret=0 if k % 6 == 5 else arm)
    src = t.bytes(struct.pack('<8f', *[t.rng.uniform(-30, 30) for _ in range(8)]))
    own = t.buf(0x40)
    return [src, own]


# -- boss2_drop_update ----------------------------------------------------------------------------------------
# (state, y, culled, counter, vel.y) for the 25 calls: the counter room's word and the frames that come round
UPDATE_CASES = [
    (0, 20.0, 0, 3, -0.1), (0, 70.0, 0, 3, -0.1), (1, 20.0, 0, 0, -0.1), (1, 20.0, 0, 7, -0.1),
    (1, 20.0, 0, 0x59, -0.1), (2, 20.0, 0, 0, -0.1), (2, 20.0, 0, 3, -0.1), (3, 20.0, 0, 0, -0.1),
    (0, -2.0, 1, 0, -0.1), (0, -2.0, 0, 0, -0.1), (1, -5.0, 1, 0, -0.1), (1, -5.0, 0, 0, -0.1),
    (1, 0.0, 0, 0, -0.1), (2, 59.9, 0, 0x58, -0.1), (0, 59.9, 1, 0x58, -0.1), (1, 30.0, 1, 0, 0.0),
    (1, 30.0, 0, 0, -0.1), (0, 60.0, 0, 2, -0.1), (1, 33.0, 0, 0, 0.5), (4, 1.0, 0, 9, -0.1),
    (1, -0.5, 0, 0, -0.3), (0, 19.0, 0, 0, -0.3), (1, 12.0, 0, 0x5A, -0.1), (1, 12.0, 0, 0x30, -0.1),
    (1, 80.0, 0, 0, -0.1),
]


def boss2_drop_update(t):
    t.ret = 'r0'
    k = _next() - 1
    state, y, culled, counter, vy = UPDATE_CASES[k]
    c = _Calls(t)
    c.replace(DROP_SPAWN, 'pp')
    room = t.buf(0x20)
    struct.pack_into('<H', t.mem, room - ARENA, counter)
    b = bytearray(t.rng.getrandbits(8) for _ in range(0x18 + 0xD4 + 0x20))
    o = 0x18
    struct.pack_into('<3f', b, o + 4, t.rng.uniform(-30, 30), y, t.rng.uniform(-30, 30))
    struct.pack_into('<3f', b, o + 0x10, 0.0, vy, 0.0)
    b[o] = culled
    b[o + 0x68] = state
    base = t.bytes(bytes(b))
    struct.pack_into('<I', t.mem, base - ARENA + o + 0xD0, room)
    return [base + o]


# -- boss2_drop_make ------------------------------------------------------------------------------------------
def boss2_drop_make(t):
    t.ret = 'r0'
    k = _next() - 1
    b = bytearray(t.rng.getrandbits(8) for _ in range(0x18 + 0xD4 + 0x44 + 0x20))
    o = 0x18
    b[o + 0x68] = t.rng.getrandbits(8)
    base = t.bytes(bytes(b))
    room = t.buf(0x60)
    struct.pack_into('<I', t.mem, base - ARENA + o + 0xD0, room)
    arm = base + o
    c = _Calls(t)
    c.replace(FAR_MAKE, 'pi>p', ret=0 if k % 6 == 5 else arm)
    sp = bytearray(t.rng.getrandbits(8) for _ in range(0x40))
    sp[0x39] = (0, 1, 0, 2)[k % 4]
    return [t.bytes(bytes(sp)), 0]
