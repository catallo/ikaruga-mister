"""tests for match/src/ship_emit.c (tools/difftest.py; match/GUIDE.md says how they are written)"""
import random
import struct

from common import ARENA
from model import _Calls

STAGE_FLAGS = 0x8C1E7D50             # stage_state_q +0x2C
TASK_CREATE = 0x8C079314

CAMERA = 0x8C1E7E90                # DAT_8c1e7e90: the camera's work (its word 2: the distance)

SIGS = {'task_create': 'ppii>p', 'task_end': 'p', 'bolt_aim_b': 'fipi', 'piece_spawn': 'cppff',
        'rand_f': '>f', 'njPushMatrixEx': '', 'njPopMatrixEx': '', 'njTranslate': 'pfff',
        'sprite_draw_here_z': 'fiipi', 'ship_emit_one': 'fipi',
        'njSin': 'h>f', 'njTranslateEx': 'p', 'sprite_draw_here_nearer': 'fiib8i', 'njCalcPointEx': 'b12p',
        'njRotateZ': 'pi', 'debris_create_at': 'fipi', 'rand16': '>i',
        'flash_create': 'ipb12iichfff', 'bullet_create': 'ippiifff', 'bullet_burst_b': 'ppcff',
        'snd_shot_play': 'pi', 'njRotateX': 'pi', 'njRotateY': 'pi', 'njGetMatrix': 'p',
        'light_point': 'ib12pff', 'model_draw_nodes_motion': 'fiippi', 'hit_list_add': 'ip', 'njSetMatrix': 'pp',
        'model_draw': 'ii', 'stage2_part_b1_draw': 'p', 'stage2_part_b0_draw': 'p', 'stage2_part_a1_draw': 'p',
        'stage2_part_a0_draw': 'p', 'ship_glow_draw': 'pi'}
CALC_POINT_ROT = 0x8C079694          # calc_point_rot: replaced by a recorder that writes the point the test chooses
NJ_CALC_POINT_EX = 0x8C03C5E4        # njCalcPointEx: replaced by a recorder that writes the point the test chooses
RAND16 = 0x8C079530                  # rand16: replaced by a recorder that returns what the test chooses


def _ship(t, dead=0):
    """a ship's work: its task header (dead at +1) before it, then 0x1200 bytes of floats (its trail and flags)"""
    head = bytearray(0x18)
    head[1] = dead
    body = struct.pack('<%df' % (0x1200 // 4), *(t.rng.uniform(-30, 30) for _ in range(0x1200 // 4)))
    return t.bytes(bytes(head) + body) + 0x18


def _seq(t, ship, state, count, side, n):
    """a sequence's work (8 bytes) after its task header"""
    addr = t.bytes(bytes(0x18) + struct.pack('<IBBBB', ship, state, count, side & 0xFF, n & 0xFF))
    return addr + 0x18


def ship_emit_one(t):
    t.shallow = True
    t.ret = None
    ship = _ship(t)
    return [t.f(-2.0, 2.0), ship, t.u32(0, 1), t.u32(0, 255)]


def ship_seq_create(t):
    t.ret = 'r0'
    calls = _Calls(t)
    work = t.bytes(bytes(t.rng.randrange(256) for _ in range(0x18 + 8))) + 0x18
    calls.replace(TASK_CREATE, 'ppii>p', work if t.u32(0, 3) else 0)   # the work, or no memory (noted)
    ship = _ship(t)
    return [ship, t.u32(0, 3), t.u32(0, 255)]


def ship_seq_update(t):
    t.ret = None
    t.shallow = True                                      # the spark's own test is ship_emit_one
    t.poke8(STAGE_FLAGS, t.rng.choice((0, 0, 0, 0, 0x2C, 0x2C, 2)))
    dead = 1 if t.u32(0, 4) == 0 else 0
    ship = _ship(t, dead=dead)
    state = t.rng.choice((0, 1, 1, 2, 2, 2, 3))
    edge = {1: (63, 63, 64, 65), 2: (16, 16, 17, 0)}.get(state)   # the ends of the counts (63 up to 64, 16 to 17)
    count = t.rng.choice(edge) if edge else t.rng.choice((4, 100, 200, 252))
    side = t.rng.choice((0, 1, 0xFF, 0x7F))
    n = t.u32(0, 255)
    return [_seq(t, ship, state, count, side, n)]


def ship_seq_draw(t):
    t.shallow = True
    t.ret = None
    cam = t.buf(0x40)
    t.poke32(CAMERA, cam)
    t.poke32(cam + 8, t.u32(0, 40))                       # the distance the camera is from the ship
    ship = _ship(t)
    return [_seq(t, ship, t.rng.choice((0, 1, 1, 2, 3)), t.u32(0, 255), t.u32(0, 1), t.u32(0, 255))]


def ship_glow_draw(t):
    t.shallow = True
    t.ret = None
    ship = _ship(t)
    side = t.u32(0, 1)
    o = ship - ARENA
    struct.pack_into('<f', t.mem, o + 0x164 + 4 * side,
                     t.rng.choice((-1.0, 0.0, 0.5, 2.0, 3.9, 4.0, 5.0, 9.0)))
    t.mem[o + 4 + side] = t.rng.choice((0, 0, 0, 1))
    struct.pack_into('<H', t.mem, o + 0x190, t.u32(0, 65535))
    return [ship, side]


def ship_trail_calc(t):
    t.shallow = True                                     # the matrix calls are fakes; the points are noted, not made
    t.ret = None
    ship = _ship(t)
    return [ship]


def ship_debris_emit(t):
    t.shallow = True
    t.ret = None
    ship = _ship(t)
    o = ship - ARENA
    side = t.u32(0, 1)
    t.mem[o + 0x184 + side] = t.u32(0, 9)               # the point it names (past 5 resets it)
    t.mem[o + 0x1D6] = t.u32(0, 255)                    # the flag bytes: kind 0x11 or 0x22
    t.mem[o + 0x216] = t.u32(0, 255)
    return [t.f(-2.0, 2.0), ship, side]


def ship_flash_burst(t):
    t.shallow = True
    t.ret = None
    calls = _Calls(t)
    point = [struct.unpack('<I', struct.pack('<f', t.rng.uniform(-50, 50)))[0] for _ in range(3)]
    calls.replace(NJ_CALC_POINT_EX, '--', 0, put=((1, point),))   # the point the burst is at (the game's own is made)
    ship = _ship(t)
    return [ship, t.u32(0, 255)]


def _part(t, base, count):
    """a spark part's block at work + base (0x80 bytes, see FxPart): floats, then part k's state and count"""
    work = t.buf(0x200)
    o = work - ARENA
    struct.pack_into('<32f', t.mem, o + base + 8, *[t.rng.uniform(-1, 1) for _ in range(32)])
    k = t.u32(0, 1)
    t.mem[o + base + k] = t.rng.choice((2, 2, 2, 2, 2, 1, 0, 3))
    struct.pack_into('<H', t.mem, o + base + 2 + 2 * k, count)
    return work, k


def _part_update(t, base):
    t.shallow = True
    t.ret = None
    r = 2 * t.u32(0, 0x7FFF) + 1                          # rand16 for the test (odd: its low bit counts too)
    calls = _Calls(t)
    calls.replace(RAND16, '>i', r)
    work, k = _part(t, base, (r & 0x3F) + 90 + t.rng.choice((-1, 0, 0, 1, 2, 40)))   # at, just past, or well past it
    return [work, k]


def ship_part_a_update(t):
    return _part_update(t, 0x14)


def ship_part_b_update(t):
    return _part_update(t, 0x94)


def _index(t, name):
    """which of the 25 calls this is (the seed's place: the same in every run, whatever ran before)"""
    st = t.rng.getstate()
    for i in range(25):
        if random.Random(i * 7919 + len(name)).getstate() == st:
            return i
    return 0


def ship_draw(t):
    # deep, with every callee a recorder (the matrix calls, the model, the light, the hit lists and the parts);
    # calc_point_rot puts the point the light is made at. Each call is a case: the wings' flag nibbles (none, left,
    # right, both, with high bits set), the bytes the draw tests, and the turn (+0x190) at, just under and over
    # its wrap
    t.ret = None
    n = _index(t, 'ship_draw')
    cam = t.buf(0x40)
    t.poke32(CAMERA, cam)
    t.poke32(cam + 8, t.u32(0, 40))
    ship = _ship(t)
    o = ship - ARENA
    nib = ((0, 0), (0, 1), (1, 0), (1, 1), (0xF0, 0x30), (0x10, 0), (0, 0x20), (0x0F, 0x0F), (0x80, 0x03), (0x03, 0xF0))
    a, b = nib[n % 10]
    t.mem[o + 0x1D7] = a | t.rng.choice((0, 0x30, 0x50))
    t.mem[o + 0x217] = b | t.rng.choice((0, 0x30, 0x50))
    if a & 0xF0 == 0xF0:
        t.mem[o + 0x1D7] = 0xF0
    for off, v in ((0xE, (0, 0, 1, 5)), (2, (0, 1, 1, 7)), (3, (0, 1, 1, 9)), (4, (0, 1, 1)), (5, (0, 1, 1))):
        t.mem[o + off] = t.rng.choice(v)
    t.mem[o + 8] = t.u32(0, 255)
    struct.pack_into('<H', t.mem, o + 0x190, (0x3EFF, 0x3F00, 0x3FFF, 0x4000, 0xFFFF, 0x1234, 0x0, 0x3F01)[(n // 3) % 8])
    point = [struct.unpack('<I', struct.pack('<f', t.rng.uniform(-50, 50)))[0] for _ in range(3)]
    calls = _Calls(t)
    calls.replace(CALC_POINT_ROT, '--', 0, 0x55, mem=((0, 3, 0, 4),), put=((1, point),))
    for tag, addr, sig in ((1, 0x8C05A460, ''), (2, 0x8C05A2DC, ''), (3, 0x8C05D18C, 'fff-'), (4, 0x8C05A9A0, 'pi'),
                           (5, 0x8C05AA34, 'pi'), (6, 0x8C05AAD0, 'pi'), (7, 0x8C05777C, 'p'), (8, 0x8C05AC4C, 'pp'),
                           (10, 0x8C07AB1C, 'ii'), (11, 0x8C08A5E4, 'ip'), (12, 0x8C0A1DE8, 'p'),
                           (13, 0x8C0A1CC0, 'p'), (14, 0x8C0A1B20, 'p'), (15, 0x8C0A19F4, 'p'), (16, 0x8C0A1EF4, 'pi')):
        calls.replace(addr, sig, 0, tag)
    calls.replace(0x8C07D194, 'i-pff', 0, 9, mem=((1, 3, 0, 4),))
    calls.replace(0x8C07AE70, 'fiippi', 0, 17)
    return [ship]
