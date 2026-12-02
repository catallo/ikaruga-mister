"""tests for match/src/boss2_spray.c (tools/difftest.py; match/GUIDE.md says how they are written). The spray's far
piece is a Boss2Far work (its make, its header before it); its callees (part_a_make, area_probe, the spawn, the far
piece's make) are recorders (_Calls) that note their arguments and give back what the test chooses; the spray's step
gets a part_a work (PartA) whose owner is a made task with its header (dying byte) before it."""
import struct

from common import ARENA
from model import _Calls
from boss2_drop import _owner, _child

PART_A_MAKE = 0x8C093ED4
AREA_PROBE = 0x8C08B1E4
FAR_MAKE = 0x8C0AB3E0
SPRAY_SPAWN = 0x8C0AB8DC
# the state is a byte (extu.b) at most 4 when it is compared, so the game's test below 0 (cmp/pz) never fails
UNREACHED = {'boss2_spray_child': 'the state is read as an unsigned byte: its signed test below 0 (8C0AB77C) never fails'}
SIGS = {
    'part_a_make': 'pi>p', 'area_probe': 'p>i', 'boss2_far_make': 'pi>p', 'boss2_spray_spawn': 'pp',
}
_CALLS = [0]


def _next():
    """which of the 25 calls this is"""
    _CALLS[0] += 1
    return _CALLS[0] % 25


# -- boss2_spray_child ----------------------------------------------------------------------------------------
# (state, owner dying, vel.x, pos.x, y, culled, flags, rot_y) for the 25 calls
CHILD_CASES = [
    (0, 1, 0.5, 0.0, 20.0, 0, 3, 0), (0, 0, 0.1, 0.0, 20.0, 0, 3, 0), (0, 0, 0.5, 0.0, 20.0, 0, 3, 0),
    (0, 0, -0.1, 0.0, 20.0, 0, 3, 0), (0, 0, -0.5, 0.0, 20.0, 0, 3, 0), (0, 0, 0.0, 0.0, 20.0, 0, 3, 0),
    (1, 0, 0.2, 0.0, 20.0, 0, 2, 0), (2, 0, 0.2, 1.0, 10.0, 0, 2, 0), (2, 0, 0.2, 3.0, 10.0, 0, 2, 0),
    (2, 0, -0.2, 3.0, 10.0, 0, 2, 0), (2, 0, -0.2, -1.0, 10.0, 0, 2, 0), (2, 0, 0.2, -3.0, 10.0, 0, 2, 0),
    (3, 0, 0.2, 0.0, 10.0, 1, 2, 0x7C00), (3, 0, 0.2, 0.0, 10.0, 0, 2, 0x9000),
    (3, 0, 0.2, 0.0, 10.0, 0, 2, 0x8400), (3, 0, 0.2, 0.0, 10.0, 1, 2, 0x7000),
    (4, 0, 0.2, 0.0, 10.0, 1, 2, 0), (5, 0, 0.2, 0.0, 10.0, 0, 2, 0), (5, 0, 0.2, 0.0, 10.0, 1, 2, 0),
    (0, 0, -0.3, 0.0, 10.0, 1, 0, 0), (0, 0, 0.3, 0.0, 10.0, 1, 0, 0), (2, 0, 0.0, 0.0, 9.0, 1, 0, 0),
    (3, 0, 0.0, 0.0, 9.0, 0, 0, 0x8000), (1, 0, 0.2, 0.0, 40.0, 1, 1, 0), (4, 0, 0.0, 0.0, -9.0, 0, 0, 0),
]


def boss2_spray_child(t):
    t.ret = 'r0'
    k = _next() - 1
    state, dying, vx, px, y, culled, flags, rot = CHILD_CASES[k]
    c = _Calls(t)
    c.replace(AREA_PROBE, 'p>i', ret=t.rng.randint(0, 1))
    work = _child(t, state, dying, (vx, t.rng.uniform(-1, 1), 0.0), y, culled, flags)
    struct.pack_into('<f', t.mem, work - ARENA + 4, px)
    struct.pack_into('<i', t.mem, work - ARENA + 0x20, rot)
    return [work]


# -- boss2_spray_spawn ----------------------------------------------------------------------------------------
def boss2_spray_spawn(t):
    t.ret = None
    k = _next() - 1
    arm = _child(t, 0, 0, (0.0, 0.0, 0.0), 0.0, 0, 3)
    c = _Calls(t)
    c.replace(PART_A_MAKE, 'pi>p', ret=0 if k % 6 == 5 else arm)
    src = t.bytes(struct.pack('<8f', *[t.rng.uniform(-30, 30) for _ in range(8)]))
    own = t.buf(0x40)
    return [src, own]


# -- boss2_spray_update ---------------------------------------------------------------------------------------
# (state, y, culled, counter, vel.y) for the 25 calls
UPDATE_CASES = [
    (0, 20.0, 0, 3, -0.1), (0, 50.0, 0, 3, -0.1), (1, 20.0, 0, 0, -0.1), (1, 20.0, 0, 7, -0.1),
    (1, 20.0, 0, 0x1F, -0.1), (2, 20.0, 0, 0, -0.1), (2, 20.0, 0, 3, -0.1), (3, 20.0, 0, 0, -0.1),
    (0, -2.0, 1, 0, -0.1), (0, -2.0, 0, 0, -0.1), (1, -5.0, 1, 0, -0.1), (1, -5.0, 0, 0, -0.1),
    (1, 0.0, 0, 0, -0.1), (0, 39.9, 0, 0, -0.1), (0, 40.0, 0, 0, -0.1), (1, 30.0, 1, 0, 0.0),
    (1, 30.0, 0, 0x20, -0.1), (1, 33.0, 0, 0, 0.5), (4, 1.0, 0, 9, -0.1), (1, -0.5, 0, 0, -0.3),
    (0, 19.0, 0, 0, -0.3), (1, 12.0, 0, 0x1E, -0.1), (1, 12.0, 0, 0x30, -0.1), (1, 80.0, 0, 0, -0.1),
    (1, 0.0, 1, 0, -0.1),
]


def boss2_spray_update(t):
    t.ret = 'r0'
    k = _next() - 1
    state, y, culled, counter, vy = UPDATE_CASES[k]
    c = _Calls(t)
    c.replace(SPRAY_SPAWN, 'pp')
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


# -- boss2_spray_make -----------------------------------------------------------------------------------------
def boss2_spray_make(t):
    t.ret = 'r0'
    k = _next() - 1
    b = bytearray(t.rng.getrandbits(8) for _ in range(0x18 + 0xD4 + 0x44 + 0x20))
    o = 0x18
    base = t.bytes(bytes(b))
    room = t.buf(0x60)
    struct.pack_into('<I', t.mem, base - ARENA + o + 0xD0, room)
    arm = base + o
    c = _Calls(t)
    c.replace(FAR_MAKE, 'pi>p', ret=0 if k % 6 == 5 else arm)
    sp = bytearray(t.rng.getrandbits(8) for _ in range(0x40))
    sp[0x39] = (0, 1, 0, 2)[k % 4]
    return [t.bytes(bytes(sp))]
