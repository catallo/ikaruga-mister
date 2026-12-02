"""tests for match/src/ship_part.c (tools/difftest.py; match/GUIDE.md says how they are written)"""
import struct

from model import _Calls

PART_C_MAKE, AIM_PLAYER_INDEX, PART_VEL_POLAR = 0x8C094414, 0x8C094524, 0x8C0A7D18
SHIPS = 0x8C1E7E88                       # ships_q: the two ships' Player pointers


def ship_part_make(t):
    # part_c_make is a recorder returning a work of 0x78 bytes whose extra pointer (+0x74) is a 0x24-byte room;
    # aim_player_index picks a ship; part_vel_polar (the matrix's, 8C0A7D18) is a recorder too: each is noted
    extra = t.buf(0x24)
    work = bytearray(t.rng.getrandbits(8) for _ in range(0x78))
    struct.pack_into('<I', work, 0x74, extra)
    pw = t.bytes(bytes(work))
    for k in range(2):
        t.poke32(SHIPS + 4 * k, t.buf(0x134))
    c = _Calls(t)
    c.replace(PART_C_MAKE, 'pi', ret=pw if t.u32(0, 4) else 0, tag=1)
    c.replace(AIM_PLAYER_INDEX, 'p', ret=t.u32(0, 1), tag=2)
    c.replace(PART_VEL_POLAR, 'pf', tag=3)
    t.ret = 'r0'
    return [t.buf(0x3C), t.u32(0, 0xFFFFFFFF)]


# ship_part_step and part_b_spin_step: deep. The aim routines (aim_angle, aim_turn) and the maths (atan2f, njCos,
# angle_diff) run as the game's code over the ships and the mode; the matrix calls of part_vel_polar and polar_point
# are recorders (polar_point gives the velocity chosen here, as polar_vel's test does); the wisp's maker is a recorder.
AIM_ANGLE_MODE = 0x8C174E4C
NJ_PUSH, NJ_POP, POLAR_POINT_ = 0x8C05A460, 0x8C05A2DC, 0x8C0796E0
WISP_AIM_A = 0x8C091748
_SEQ = [0]                       # the calls so far: the (state, released, culled) combinations run in turn
UNREACHED = {}


def _ships_for(t):
    """the two ships (ships_q) at places of their own, and the players' mode (0 to 3)"""
    for k in range(2):
        b = bytearray(0x140)
        struct.pack_into('<2f', b, 0x60, t.rng.uniform(-30, 30), t.rng.uniform(-40, 40))
        t.poke32(SHIPS + 4 * k, t.bytes(bytes(b)))
    t.poke8(AIM_ANGLE_MODE, t.rng.choice((0, 1, 2, 3)))


def _owner(t):
    """0, or the work of a task (its 0x18-byte header before it: the dying byte at +1 is 0 or 1)"""
    h = bytearray(t.rng.getrandbits(8) for _ in range(0x18 + 0x40))
    h[1] = t.rng.choice((0, 1))
    base = t.bytes(bytes(h))
    return 0 if t.rng.random() < 0.3 else base + 0x18


def _polar(t, c):
    c.replace(NJ_PUSH, '', tag=2)
    c.replace(NJ_POP, '', tag=3)
    words = [struct.unpack('<I', struct.pack('<f', t.rng.uniform(-6.0, 6.0)))[0] for _ in range(3)]
    c.replace(POLAR_POINT_, 'fi-', put=((1, words),), tag=4)


def ship_part_step(t):
    # the (state, released, culled) combinations run in turn over the calls; the timer, frames, turn and owner vary
    k = _SEQ[0] % 24
    _SEQ[0] += 1
    state, released, culled = k % 4, (k // 4) % 2, (k // 8) % 3 != 0
    rng = t.rng
    _ships_for(t)
    c = _Calls(t)
    c.replace(WISP_AIM_A, 'fipi', tag=1)
    _polar(t, c)
    owner = _owner(t)
    ex = bytearray(rng.getrandbits(8) for _ in range(0x24))
    ex[0] = released
    ex[1] = rng.choice((0, 1))
    if state == 2 and released == 0:
        # held in state 2: the timer is past 0x102 or not; k 10 (culled) is exactly 0x102, the edge
        timer = 0x102 if k == 10 else rng.choice((0x101, 0x103, 0x200))
    else:
        timer = rng.choice((0, 14, 15, 15, 16, 0x101, 0x102, 0x103, 0x200))
    struct.pack_into('<H', ex, 2, timer)
    struct.pack_into('<H', ex, 4, rng.choice((0, 1, 15, 16, 40)))
    struct.pack_into('<i', ex, 8, rng.choice((-32, 0, 8, 0x100, 0x11F, 0x120, 0x140)))
    struct.pack_into('<f', ex, 0x14, rng.uniform(-30, 30))
    struct.pack_into('<f', ex, 0x18, rng.uniform(-40, 40))
    struct.pack_into('<f', ex, 0x1C, rng.uniform(-2, 2))
    struct.pack_into('<I', ex, 0x20, owner)
    extra = t.bytes(bytes(ex))
    w = bytearray(rng.getrandbits(8) for _ in range(0x78))
    w[0x68] = state
    w[0] = culled
    w[0x2A] = rng.getrandbits(8)
    struct.pack_into('<3f', w, 4, rng.uniform(-30, 30), rng.uniform(-40, 40), rng.uniform(-2, 2))
    struct.pack_into('<3f', w, 0x10, rng.uniform(-1, 1), rng.uniform(-1, 1), 0.0)
    struct.pack_into('<i', w, 0x20, rng.choice((0, 0x4000, -0x3000, 0x7FFF, 0x12345)))
    struct.pack_into('<i', w, 0x24, rng.choice((0, 0x100, -0x2000)))
    struct.pack_into('<I', w, 0x74, extra)
    t.ret = 'r0'
    return [t.bytes(bytes(w))]


def part_b_spin_step(t):
    # state and culled run in turn over 8 combinations; the counter, power and angle vary
    k = _SEQ[0] % 8
    _SEQ[0] += 1
    state, culled = k % 4, k // 4
    rng = t.rng
    _ships_for(t)
    c = _Calls(t)
    c.replace(WISP_AIM_A, 'fipi', tag=1)
    _polar(t, c)
    ex = bytearray(rng.getrandbits(8) for _ in range(0x24))
    struct.pack_into('<H', ex, 2, rng.choice((0, 15, 16, 17, 0xEF, 0xF0, 0xF1, 0xFFFF)))
    power = {1: (0x100, 0x11F, 0x120, 0x140), 2: (8, 0x100, 0x140)}.get(state, (-16, 0, 8, 0x100, 0x11F, 0x120, 0x140))
    struct.pack_into('<i', ex, 8, rng.choice(power))
    if state == 2:
        struct.pack_into('<H', ex, 2, rng.choice((0xEF, 0xF0, 0xF1, 0xFFFF)))
    struct.pack_into('<H', ex, 0xC, rng.getrandbits(16))
    struct.pack_into('<f', ex, 0x10, rng.uniform(-1, 1))
    extra = t.bytes(bytes(ex))
    w = bytearray(rng.getrandbits(8) for _ in range(0x7C))
    w[0x68] = state
    w[0] = culled
    w[0x2A] = rng.getrandbits(8)
    struct.pack_into('<3f', w, 4, rng.uniform(-30, 30), rng.uniform(-40, 40), rng.uniform(-2, 2))
    struct.pack_into('<3f', w, 0x10, rng.uniform(-1, 1), rng.uniform(-1, 1), 0.0)
    struct.pack_into('<i', w, 0x20, rng.choice((0, 0x4000, -0x3000, 0x7FFF, 0x12345)))
    struct.pack_into('<i', w, 0x24, rng.choice((0, 0x100, -0x2000)))
    struct.pack_into('<I', w, 0x78, extra)
    t.ret = 'r0'
    return [t.bytes(bytes(w))]
