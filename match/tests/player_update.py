"""tests for match/src/player_update.c (tools/difftest.py; match/GUIDE.md says how they are written)"""
import random
import struct

from common import ARENA
from model import _Calls

POLAR_POINT, PLAYER_HIT_SET = 0x8C0796E0, 0x8C0884A8
SHIPS = 0x8C1E7E88             # the ships' work, by player: 4-byte pointers (ships_q)

SIGS = {
    'demo_input': 'i', 'charge_create': 'i', 'motion_last': 'ii>f', 'player_mode_set': 'p', 'chain_reset': 'i',
    'player_clear_input': 'i', 'ship_burst': 'p', 'snd_midi_play': 'pi>i', 'player_home': 'p', 'power_sub': 'ii',
    'player_move': 'p', 'motion_step': 'iiipf>i', 'stage_rank_end': 'i', 'FUN_8c08b1e4': 'b12>i', 'njSin': 'i>f',
    'task_create': 'ppii>p', 'task_end': 'p', 'njSqrt': 'f>f', 'atan2f': 'ff>f',
    'polar_point': 'fip', 'player_hit_set': 'cff',
}


def _ship(t, pl, state, pos):
    """a ship's work of 0x134 bytes: the player at +2, the state at +3, the place at +0x60"""
    body = bytearray(t.rng.randrange(256) for _ in range(0x134))
    body[2] = pl
    body[3] = state
    struct.pack_into('<3f', body, 0x60, *pos)
    return t.bytes(bytes(body))


def player_home(t):
    w = t.buf(0x134)
    t.mem[w - ARENA + 2] = t.u32(0, 1)
    return [w]


def player_pair_q(t):
    # deep, but polar_point (njCalcPointEx) and player_hit_set are recorders: a shallow polar_point would leave
    # its output point unwritten, and the routine would pass the stack's leftovers on
    c = _Calls(t)
    px, py = (struct.unpack('<I', struct.pack('<f', t.rng.uniform(-3, 3)))[0] for _ in range(2))
    c.replace(POLAR_POINT, 'fi-', 0, 2, put=((1, [px, py, 0]),))
    c.replace(PLAYER_HIT_SET, 'cff', 0, 3)
    near = t.rng.random() < 0.6
    a = [t.rng.uniform(-40, 40), t.rng.uniform(-40, 40), 0.0]
    spread = 3.0 if near else 30.0
    b = [a[0] + t.rng.uniform(-spread, spread), a[1] + t.rng.uniform(-spread, spread), 0.0]
    if t.rng.random() < 0.2:
        b = [a[0], a[1] - 1.0, 0.0]
    t.poke32(SHIPS, _ship(t, 0, t.rng.choice((0, 2, 2, 4)) if t.rng.random() < 0.8 else 2, a))
    t.poke32(SHIPS + 4, _ship(t, 1, t.rng.choice((0, 2, 2, 4)) if t.rng.random() < 0.8 else 2, b))
    return []


def player_pair_create(t):
    return []


DAT_8C1E7E84, DAT_8C1E7E85, DAT_8C1E7D78 = 0x8C1E7E84, 0x8C1E7E85, 0x8C1E7D78

SIGS.update({'player_input_q': 'p', 'player_fire_q': 'p', 'FUN_8c0873c8': 'p', 'FUN_8c089ac4': 'i', 'njSin': 'i>f',
             'FUN_8c089860': 'ii', 'FUN_8c0872e8': 'i', 'FUN_8c0894cc': 'iipif', 'FUN_8c08e598': 'iipp-i',
             'shot_create_q': 'iip-i', 'snd_shot_play': 'pi', 'power_sub': 'ii'})
POWER, PADS_FIRE, PADS_BITS = 0x8C1E7D24, 0x8C1E7E85, 0x8C1E7E84


def player_move(t):
    t.shallow = True
    pl = t.u32(0, 1)
    body = bytearray(t.rng.randrange(256) for _ in range(0x134))
    body[2] = pl
    struct.pack_into('<f', body, 0x40, t.rng.choice((0.0, 0.5, 1.0, 1.55, 1.6, 2.0)))
    struct.pack_into('<f', body, 0x3C, t.rng.choice((0.5, 0.25, 1.0)))
    struct.pack_into('<3f', body, 0x60, *[t.rng.uniform(-40, 40) for _ in range(3)])
    struct.pack_into('<2f', body, 0x78, *[t.rng.choice((0.0, 0.1, -0.2)) for _ in range(2)])
    struct.pack_into('<h', body, 0x1E, t.rng.choice((0, 0x2000, 0x3800, 0x3C00, 0x1000, 0x2400)))
    struct.pack_into('<i', body, 0x2C, t.rng.randrange(-100000, 100000))
    struct.pack_into('<i', body, 0x24, t.rng.randrange(-100000, 100000))
    struct.pack_into('<i', body, 0x28, t.rng.randrange(-100000, 100000))
    if t.rng.random() < 0.5:
        body[0] = 0
        body[1] &= 0xCF
    w = t.bytes(bytes(body))
    # the demonstration's stream pointer, read whole: none, one whose low byte is 0 (a C that read a byte took the
    # pad then: the demonstration's ship stood still every 256th byte of its stream), others
    t.poke32(DAT_8C1E7D78, t.rng.choice((0, 0, 0x8C0E7F00, 0x8C0E8000, 0x8C0E7E06, 1)))
    t.poke8(DAT_8C1E7E84 + 2 * pl, t.u32(0, 15))
    t.poke8(DAT_8C1E7E85 + 2 * pl, t.rng.choice((0, 0x40, 0x20)))
    for i in (0, 1):
        t.poke32(SHIPS + 4 * i, _ship(t, i, 2, [0.0, 0.0, 0.0]))
    return [w]


def player_fire_q(t):
    # deep (power_sub, the power gauge's own routine, runs: the loop over the shots takes 10 a time), with the
    # routines that make sounds, effects and shots replaced by recorders
    c = _Calls(t)
    for tag, (addr, sig) in enumerate([(0x8C089860, 'ii'), (0x8C0872E8, 'i'), (0x8C0894CC, 'iipif'),
                                       (0x8C088A08, 'iip-i'), (0x8C07E1B0, 'pi'), (0x8C08E598, 'iipp-i')], 2):
        # a shot's place and speed are noted too (3 words each, from the pointers)
        c.replace(addr, sig, 0, tag, mem=((2, 3, 0, 4), (3, 3, 0, 4)) if addr == 0x8C088A08 else ())
    # the cases, in turn, so that every branch runs in the 25 calls: power (0 to 30), the delay, the request, the
    # wait, the alternate pattern, the pad's bits (0x10 fire), the mode (0x10: the second kind) and the roll
    case = t.u32(0, 6)
    body = bytearray(t.rng.randrange(256) for _ in range(0x134))
    pl = t.u32(0, 1)
    power = (0, 9, 10, 25, 30, 15, 0)[case]
    body[2] = pl
    body[0x06] = t.rng.choice((0, 1))                       # side
    body[0x11] = (0, 2, 0, 0, 0, 0, 0)[case]                   # fire_delay
    body[0x07] = 1 if case not in (2, 6) else 0                      # fire_req
    body[0x04] = (0, 0, 0, 3, 0, 0, 5)[case]                   # fire_wait
    body[0x05] = (1, 0, 1, 0, 1, 0, 1)[case]                   # fire_alt
    body[0x9E] = (0x10, 0, 0x10, 0x73, 0, 0x10, 0)[case]       # mode
    struct.pack_into('<h', body, 0x1E, 0x2000 if case == 5 else 0)
    t.poke8(POWER + pl, power)
    bits = (t.rng.randrange(256) & ~0x10) | (0x10 if case in (0, 1, 4, 5) else 0)
    t.poke8(PADS_BITS + 2 * pl, bits)
    t.poke8(PADS_FIRE + 2 * pl, 0x20 if case == 5 else 0x40 if case == 4 else 0)
    w = t.bytes(bytes(body))
    for i in (0, 1):
        ship = t.buf(0x134)
        t.mem[ship - ARENA + 2] = i
        t.poke32(SHIPS + 4 * i, ship)
    return [w]


# player_update_q and player_create_q live on the game's state: the two ships of the snapshots (the first is flying
# in stage 1, the second is not in the game), with the state, the flags and the stage's variables poked
PLAYER_UPDATE = 0x8C087A38
STAGE, G_ATTRACT, G_MODE_PREV, E40, E4C, E54, E34 = 0x8C1E7D24, 0x8C174E48, 0x8C174E24, 0x8C174E40, 0x8C174E4C, 0x8C174E54, 0x8C174E34
SNAPS = ('stage1_a', 'stage1_b', 'stage1_c', 'stage1_d')


def _index(t, name):
    """which of the 25 calls this is (the seed's place: the same in every run, whatever ran before)"""
    st = t.rng.getstate()
    for i in range(25):
        if random.Random(i * 7919 + len(name)).getstate() == st:
            return i
    return 0


def _stage(t, stock=None):
    """the stage's variables the update and the creation read: the stocks, the sides, the globals"""
    for pl in (0, 1):
        t.poke8(STAGE + 2 + pl, t.rng.choice((0, 0, 1, 2)) if stock is None else stock)
        t.poke8(STAGE + 4 + pl, t.rng.choice((0, 1, 2)))
    t.poke8(G_ATTRACT, t.rng.choice((0, 0, 1)))
    t.poke8(E40, t.rng.choice((0, 1)))
    t.poke8(G_MODE_PREV, t.rng.choice((6, 6, 3)))
    t.poke8(E4C, t.rng.randrange(4))
    t.poke8(E54, t.rng.randrange(4))
    t.poke8(E34, t.rng.randrange(4))
    t.poke8(STAGE + 0x2A, t.rng.randrange(256))
    t.poke8(STAGE + 0x2C, t.rng.randrange(256))
    t.poke32(STAGE + 0x54, t.rng.choice((0, 0, 1)))


# the 25 calls of player_update_q, one case each: (state, what it varies)
#   state 1: the angle; state 2: (entry_wait, flags1 | 0 bit 8 set, blink); state 3: (out_count, attract, E40, prev, stock)
_UPDATE_CASES = (
    (0,), (0,),
    (1, 0x1000), (1, 0x3E7F), (1, 0x3E80), (1, 0x3E80), (1, 0x4000), (1, 0x3FFF), (1, 0x4100),
    (2, 0, 0, 0), (2, 0, 0, 5), (2, 1, 0, 0), (2, 1, 0, 0), (2, 1, 8, 1), (2, 1, 8, 5), (2, 1, 0, 1), (2, 1, 0, 0),
    (3, 59, 1, 0, 6, 0), (3, 59, 0, 0, 6, 0), (3, 59, 0, 1, 6, 0), (3, 59, 0, 1, 3, 2), (3, 10, 0, 0, 6, 1),
    (3, 59, 0, 1, 3, 0), (4,), (5,),
)


def player_update_q(t):
    t.shallow = True
    n = _index(t, 'player_update_q')
    snap = t.snapshot(t.rng.choice(SNAPS))
    case = _UPDATE_CASES[n]
    w = snap.tasks(PLAYER_UPDATE)[n % 2]
    _stage(t)
    t.poke8(w + 3, case[0])
    for off in (0x74, 0x78, 0x7C, 0x80, 0x84, 0x88, 0x8C):              # words the update clears or sets
        t.poke32(w + off, t.rng.getrandbits(32))
    t.poke8(w + 0x44, (0, 2, 4, 3, 0, 1)[n % 6])                         # the counter
    t.poke8(w + 0x10, (0, 1, 5)[n % 3])                                  # the timer
    t.poke8(w + 1, t.rng.randrange(256))
    t.poke8(w, t.rng.choice((0, 0, 8)))
    if n == 0:
        t.poke8(w + 1, 0)                                                # none of the bits the start sets
    if case[0] == 1:
        t.poke32(w + 0x1C, case[1])                                      # the angle (a halfword: the next field too)
    elif case[0] == 2:
        t.poke8(w + 1, t.rng.randrange(256) & ~8 | case[2])             # flags1 bit 8: the ship is not to be hit
        t.poke8(w, t.rng.choice((0, 0, 1)))
        t.poke8(w + 0x18, case[3])                                       # the blink
        t.poke8(w + 0x19, 0)
        t.poke8(w + 0xA4, case[1])                                       # the probe's wait
        t.poke8(w + 0xA5, 0)
        _stage(t, stock=(0, 2, 0, 2, 0, 2, 0, 2)[n - 9])
        t.poke8(E4C, 3)
    elif case[0] == 3:
        t.poke8(w + 0x1A, case[1])
        t.poke8(w + 0x1B, 0)
        t.poke8(G_ATTRACT, case[2])
        t.poke8(E40, case[3])
        t.poke8(G_MODE_PREV, case[4])
        t.poke8(STAGE + 2 + w_pl(snap, w), case[5])
    return [w]


def w_pl(snap, w):
    return snap.r8(w + 2)


def player_create_q(t):
    # deep: the task, the model's first frame, the two parts' set-up and the player's input all run on the game's
    # state (the last five calls have the first to fifth syMalloc fail: no task)
    snap = t.snapshot(t.rng.choice(SNAPS))
    pl = t.u32(0, 1)
    for i in range(0x14C // 4 + 4):                 # the task's memory is not clean
        t.poke32(0x8CA00000 + 4 * i, t.rng.getrandbits(32))
    _stage(t)
    t.poke8(STAGE + 0x15, t.rng.choice((0, 0, 1)))
    return [pl]
