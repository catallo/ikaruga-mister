"""tests for match/src/boss_ring.c (tools/difftest.py; match/GUIDE.md says how they are written). A ring's work (0x5C bytes,
its task header before it is not needed: its update takes the ring) points at the big boss, whose work (0x6C4 bytes: its
core pointer, flags 0x3F0 and 0x47) points at its core (its angle at +0x10). The ring's box points at its own copy of the
points, as box_init makes it. Its tasks (task_create, task_end), its follow and the shot it fires (boss_shot_make, which the
game runs) are recorders or the game's own code; the area calls and the sine and cosine run as the game's. The camera is not
used here. The stage setting 8C174E18 and the big boss's centre (8C200E08) are poked."""
import struct

from common import ARENA
from model import _Calls

TASK_CREATE = 0x8C079314
TASK_END = 0x8C079474
FOLLOW_CREATE = 0x8C08E598
BOSS_CENTRE = 0x8C200E08
SETTING = 0x8C174E18
TABLE_A, TABLE_B = 0x8C0F6BA4, 0x8C0F6BC4
SIGS = {'task_create': 'ppii>p', 'task_end': 'p', 'follow_create': 'iipb12pi'}
_CALLS = [0]


def _next():
    """which of the 25 calls this is (0 to 24, in order)"""
    _CALLS[0] += 1
    return (_CALLS[0] - 1) % 25


def _boss(t, flag_3f0, flag_47, angle):
    """the big boss's work: its core (0x380 bytes, the angle at +0x10) at +0, its flags at +0x3F0 and +0x47"""
    core = bytearray(t.rng.getrandbits(8) for _ in range(0x380))
    struct.pack_into('<i', core, 0x10, angle)
    b = bytearray(t.rng.getrandbits(8) for _ in range(0x6C4))
    struct.pack_into('<I', b, 0, t.bytes(bytes(core)))
    b[0x3F0] = flag_3f0
    b[0x47] = flag_47
    return t.bytes(bytes(b))


def _ring(t, boss, flags, timer, count, offset, table=TABLE_A):
    """a ring's work (0x5C bytes): its boss, flags, timer, count, offset, its table; its box's points are its own copy"""
    b = bytearray(t.rng.getrandbits(8) for _ in range(0x5C))
    struct.pack_into('<I', b, 0, boss)
    b[4] = flags
    struct.pack_into('<HH', b, 6, timer, count)
    struct.pack_into('<i', b, 0xC, offset)
    struct.pack_into('<I', b, 0x20, table)
    a = t.bytes(bytes(b))
    struct.pack_into('<HH', t.mem, a - ARENA + 0x44, 0, 4)        # the box as box_init leaves it: flags 0, 4 points
    struct.pack_into('<I', t.mem, a - ARENA + 0x58, a + 0x24)     # the box's points: box_init's pts pointer
    return a


def _centre(t):
    """the big boss's centre, poked (x and y: 8C200E08 and 8C200E0C)"""
    x, y = t.rng.uniform(-30, 30), t.rng.uniform(-30, 30)
    t.pokef(BOSS_CENTRE, x)
    t.pokef(BOSS_CENTRE + 4, y)


# -- boss_ring_place --------------------------------------------------------------------------------------------
def boss_ring_place(t):
    t.ret = None
    _centre(t)
    boss = _boss(t, 1, 0, t.u32(0, 0xFFFF))
    return [_ring(t, boss, 0, 0, 0, t.u32(0, 0xFFFF))]


# -- boss_ring_update -------------------------------------------------------------------------------------------
def boss_ring_update(t):
    """k: the boss's flag 0x3F0 clear on k % 6 == 5 (the ring ends); its flag 0x47 set on most calls; its frame counter a
    multiple of 8 on even k (so it fires), else not; the setting 0, 1 and other by k % 3; flags bit 0 by k // 2; counts 0 to 9"""
    t.ret = None
    k = _next()
    _Calls(t).replace(TASK_END, 'p')
    _Calls(t).replace(TASK_CREATE, 'ppii>p', ret=t.buf(0x18 + 0x8C) + 0x18)
    _Calls(t).replace(FOLLOW_CREATE, 'iipb12pi')
    t.poke8(SETTING, (0, 1, 2)[k % 3])
    _centre(t)
    boss = _boss(t, 0 if k % 6 == 5 else 1, 1 if k % 5 != 4 else 0, t.u32(0, 0xFFFF))
    timer = 8 * t.u32(0, 3) if k % 2 == 0 else t.u32(0, 0xFFFF) | 1
    ring = _ring(t, boss, ((k // 2) & 1) | (0x80 if k % 4 == 3 else 0), timer, t.u32(0, 9), t.u32(0, 0xFFFF),
                 TABLE_B if k % 4 == 3 else TABLE_A)
    return [ring]


# -- boss_ring_make ---------------------------------------------------------------------------------------------
def boss_ring_make(t):
    t.ret = None
    k = _next()
    arm = t.buf(0x18 + 0x5C)
    _Calls(t).replace(TASK_CREATE, 'ppii>p', ret=0 if k % 5 == 4 else arm + 0x18)
    _centre(t)
    boss = _boss(t, 1, 0, t.u32(0, 0xFFFF))
    return [boss, t.u32(0, 0xFFFF), (0x80, 0x81, 0, 1, 0x80)[k % 5]]
