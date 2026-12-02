"""tests for match/src/boss_side_update.c (tools/difftest.py; match/GUIDE.md says how they are written). A boss side's work
(0xFC bytes, its task header before it) is built here with the fields that steer the update set from a plan: each call takes
the next case (a move, a state, the counters), and the things every call goes through (the hit points, the swing, the
shots, the aim's turn) take their own turns with the call's number. What the update calls (sounds, matrix calls, shots,
pieces, bursts, the motion) is a recorder (_Calls) that notes its arguments and gives back what the test chooses;
njSin, njCos and rand16 run as the game's own. The update has 6 moves, a swing of 3 states, and shots: more than 25
calls reach all of it, so one call goes by each case (boss_side_update.calls)."""
import random
import struct

from model import _Calls
from common import ARENA

UNREACHED = {'boss_side_update': 'the switch\'s test for a phase below 0 (8C0ACA9C) never holds: the phase is a byte the game zero-extends'}

W = 0xFC
SETTING = 0x8C174E18
STAGE_FLAGS = 0x8C1E7D50
RAND_SEED = 0x8C174E90
SHIPS = 0x8C1E7E88
A = dict(stage_bar_set=0x8C08FF98, njPushMatrixEx=0x8C05A460, njPopMatrixEx=0x8C05A2DC, njTranslate=0x8C05D18C,
         njRotateZ=0x8C05AAD0, njCalcPointEx=0x8C03C5E4, snd_shot_play=0x8C07E1B0, snd_midi_play=0x8C07DD44,
         kill_fx_b=0x8C090568, bullet_burst_b=0x8C08BE38, fork_ctl_make=0x8C0B3A78, players_dec_26=0x8C08260C,
         task_end=0x8C079474, wide_shot_fire=0x8C0AEB48, satellite_make=0x8C0ADBF8, aim_player_index=0x8C094524,
         shot_pair_fire=0x8C0AE708, wisp_aim_a=0x8C091748, piece_spawn=0x8C08C4F4, aim_angle=0x8C094550,
         angle_diff=0x8C088B00, motion_step=0x8C07CC64)

# the cases: field values (by name) for the work and 'seed' (the low bits rand16 gives, in order)
CASES = [
    dict(phase=5, state=0, dead_a=0, dead_b=0, hp_a=0, hp_b=0, level=0, tick=3, sub=0),          # both burst, state 1
    dict(phase=5, state=0, dead_a=0, dead_b=0, hp_a=0, hp_b=7, level=0, tick=3, sub=0),          # only the first
    dict(phase=5, state=0, dead_a=0, dead_b=0, hp_a=7, hp_b=0, level=0, tick=3, sub=0),          # only the second
    dict(phase=5, state=0, dead_a=1, dead_b=1, hp_a=0, hp_b=0, level=0, tick=3, sub=0),          # both done: state 1
    dict(phase=5, state=0, dead_a=1, dead_b=1, hp_a=0, hp_b=0, level=2, tick=3, sub=0),          # level not 0
    dict(phase=5, state=0, dead_a=1, dead_b=0, hp_a=0, hp_b=3, level=0, tick=3, sub=0),
    dict(phase=5, state=1, delay=0x3C, tick=3, sub=0),                                           # the burst
    dict(phase=5, state=1, delay=9, tick=3, sub=0),
    dict(phase=5, state=2, tick=3, sub=0),
    dict(phase=5, state=2, tick=0, ending=1, sub=0),                                             # the end
    dict(phase=5, state=2, tick=0, ending=0, sub=0),                                             # a wide shot
    dict(phase=5, state=2, tick=0x4F, ending=0, sub=0),                                          # the tick wraps
    dict(phase=0, state=2, tick=3, setting=0, sub=0, time=0),
    dict(phase=0, state=2, tick=3, setting=1, sub=0, time=0x396),
    dict(phase=0, state=2, tick=3, setting=2, sub=0, time=0x300),
    dict(phase=1, state=2, tick=3, time=0x395, sub=0),
    dict(phase=1, state=2, tick=3, time=0x400, sub=0, ship_x=-5.0, x=3.0, vy=-0.5, landed=1),    # ship, x over: -0.1
    dict(phase=1, state=2, tick=3, time=0x500, sub=0, ship_x=9.0, x=3.0, vy=0.17, landed=1),     # x under: 0.1; the clamp
    dict(phase=1, state=2, tick=3, time=0x570, sub=0, ship_x=9.0, x=3.0, vy=0.2, landed=1, y=-40.0),
    dict(phase=1, state=2, tick=3, time=0x571, sub=0, x=-3.0, vy=0.17, landed=1, y=-30.0),       # past the ship's turn: 0
    dict(phase=1, state=2, tick=3, time=0x4A8, sub=0, x=3.0, vy=0.01, landed=1, y=-33.0),        # limit -32.5: no rise cut
    dict(phase=1, state=2, tick=3, time=0x4A7, sub=0, x=3.0, vy=0.01, landed=1, y=-33.0),        # limit -37.5
    dict(phase=1, state=2, tick=3, time=0x4A7, sub=0, x=3.0, vy=-0.01, landed=1, y=-30.0),       # not rising
    dict(phase=1, state=2, tick=3, time=0x61E, sub=0, x=3.0, vy=0.1, landed=0, y=-30.0),
    dict(phase=1, state=2, tick=3, time=0x61F, sub=0, x=3.0, vy=0.1, landed=0, y=-30.0),         # the end of the rise
    dict(phase=2, state=2, tick=3, curve=0x7FFF, sub=0),
    dict(phase=2, state=2, tick=3, curve=0x1000, sub=0),
    dict(phase=2, state=2, tick=3, curve=0x8000, sub=0),
    dict(phase=2, state=2, tick=0x4F, curve=0x8000, sub=0, setting=0, seed=[1]),
    dict(phase=2, state=2, tick=0x4F, curve=0x9000, sub=0, setting=1, seed=[0]),
    dict(phase=2, state=2, tick=0x4F, curve=0x9000, sub=0, setting=2, seed=[1]),
    dict(phase=2, state=2, tick=0x4F, curve=0x9000, sub=0, setting=3, seed=[0]),
    dict(phase=3, state=0, tick=3, time=0x50, sub=0, step=3),
    dict(phase=3, state=0, tick=3, time=0x56, sub=0, step=0xF),                                  # step 0x10, state 0
    dict(phase=3, state=2, tick=3, time=0x56, sub=0, step=0xF),                                  # step 0x10, over
    dict(phase=3, state=0, tick=3, time=0x56, sub=0, step=1, x=2.0),                             # no random shift
    dict(phase=3, state=2, tick=3, time=0x56, sub=0, step=6, x=2.0),
    dict(phase=3, state=0, tick=3, time=0x56, sub=0, step=5, x=0.0, seed=[0]),                   # +10: 10, down 20
    dict(phase=3, state=0, tick=3, time=0x56, sub=0, step=5, x=0.0, seed=[1]),                   # -10: -10, up 20
    dict(phase=3, state=0, tick=3, time=0x56, sub=0, step=5, x=3.0, seed=[1]),                   # -7: kept
    dict(phase=3, state=0, tick=3, time=0x56, sub=0, step=5, x=3.0, seed=[0]),                   # 13: down 20
    dict(phase=4, state=0, tick=3, curve=0x1000, step=0x10, sub=0),
    dict(phase=4, state=0, tick=3, curve=0x1000, step=5, sub=0),
    dict(phase=4, state=0, tick=3, curve=0x8000, step=0x10, sub=0),                              # the end: phase 5
    dict(phase=4, state=0, tick=3, curve=0x8000, step=5, sub=0, x=0.0, seed=[1]),                # kind 3
    dict(phase=4, state=0, tick=3, curve=0x8000, step=5, sub=0, x=4.0, seed=[0]),                # kind 2
    dict(phase=4, state=0, tick=3, curve=0x8000, step=5, sub=0, x=-4.0, seed=[1]),               # kind 1
    dict(phase=4, state=0, tick=3, curve=0x8000, step=1, sub=0, x=-4.0, seed=[1]),               # no shot
    dict(phase=4, state=2, tick=3, curve=0x8000, step=5, sub=0, x=-4.0, seed=[0]),
    dict(phase=5, state=2, tick=3, sub=1, swing=0x1000),                                         # the swing rises
    dict(phase=5, state=2, tick=3, sub=1, swing=0x3FFF),
    dict(phase=5, state=2, tick=3, sub=1, swing=0x4000),                                         # and stops
    dict(phase=5, state=2, tick=3, sub=2, swing=0x1000, mdone=1, step=0x10, spin_to=0x200, spin_rate=5, flags=4, kind=0xFFFF),
    dict(phase=5, state=2, tick=3, sub=2, swing=0x3FC0, mdone=0, step=3, spin_to=0x70, spin_rate=0x90, flags=4),
    dict(phase=5, state=2, tick=3, sub=2, swing=0x4000, mdone=1, step=3, spin_to=0x200, spin_rate=0x200, flags=0),
    dict(phase=5, state=2, tick=3, sub=2, swing=0x4000, mdone=0, step=3, spin_to=0x200, spin_rate=0x300, flags=0),
    dict(phase=6, state=2, tick=3, sub=3, swing=0x1000),
    dict(phase=5, state=2, tick=3, sub=2, swing=0x3FFF, mdone=1, step=3, spin_to=0x70, spin_rate=0x60, flags=4, kind=0xFFFF),
    dict(phase=5, state=1, delay=3, tick=3, sub=0, turn_rate=-0xC0, diff=5),                     # at the limit, turning
    dict(phase=5, state=1, delay=3, tick=3, sub=0, turn_rate=0xC0, diff=0),
    dict(phase=5, state=1, delay=3, tick=3, sub=0, turn_rate=-0xBF, diff=5),                                         # a swing past 2
    dict(phase=3, state=0, tick=3, time=0x10, sub=0, step=3, wait=0, level=0, shot_n=0, shot_k=0),     # the shots
    dict(phase=3, state=0, tick=3, time=0x10, sub=0, step=3, wait=0, level=1, shot_n=1, shot_k=2),
    dict(phase=3, state=0, tick=3, time=0x10, sub=0, step=3, wait=0, level=2, shot_n=40, shot_k=3),
    dict(phase=3, state=0, tick=3, time=0x10, sub=0, step=3, wait=0, level=4, shot_n=40, shot_k=0),
    dict(phase=3, state=0, tick=3, time=0x10, sub=0, step=3, wait=0, level=4, shot_n=40, shot_k=4),   # none this time
    dict(phase=3, state=0, tick=3, time=0x10, sub=0, step=3, wait=0, level=3, shot_n=40, shot_k=5),   # wraps
    dict(phase=3, state=0, tick=3, time=0x10, sub=0, step=3, wait=1, level=2, shot_n=40, shot_k=5),   # the wait ends
    dict(phase=3, state=0, tick=3, time=0x10, sub=0, step=3, wait=9, level=1, shot_n=40, shot_k=5),
    dict(phase=3, state=0, tick=3, time=0x10, sub=0, step=0x10, wait=0, level=1, shot_n=40, shot_k=0),
    dict(phase=2, state=0, tick=3, curve=0x1000, sub=0, step=3, wait=0, level=1, shot_n=40, shot_k=0),
    dict(phase=4, state=0, tick=3, curve=0x1000, sub=0, step=3, wait=0, level=3, shot_n=2, shot_k=1),
    dict(phase=5, state=1, delay=3, tick=3, sub=0, step=3, wait=0, level=3, shot_n=2, shot_k=1),
]


def _index(t, name):
    """which call this is (the generator is seeded by it: tools/difftest.py)"""
    for s in range(128):
        if random.Random(s * 7919 + len(name)).getstate() == t.rng.getstate():
            return s
    return 0


def _seed(rng, lows):
    """a seed of rand16 whose first results have these low bits (the others' are the generator's own)"""
    while True:
        seed = rng.getrandbits(32)
        s, ok = seed, True
        for want in lows:
            x = (s * 4 + 2) & 0xFFFFFFFF
            s = ((x * (x + 1)) & 0xFFFFFFFF) >> 2
            ok &= (s & 1) == want
        if ok:
            return seed


def _words(rng):
    vals = [rng.uniform(-20.0, 20.0) for _ in range(3)]
    return list(struct.unpack('<3I', struct.pack('<3f', *vals)))


def boss_side_update(t):
    t.ret = None
    i = _index(t, 'boss_side_update')
    o = CASES[i % len(CASES)]
    rng = t.rng
    t.poke32(RAND_SEED, _seed(rng, o['seed']) if 'seed' in o else rng.getrandbits(32))
    t.poke8(SETTING, o.get('setting', i % 3))
    t.poke8(STAGE_FLAGS, o.get('flags', 4 if i % 3 else rng.choice((0, 2))))
    ship = t.bytes(bytes(0x80))
    for k in range(3):
        t.pokef(ship + 0x60 + 4 * k, o.get('ship_x', rng.uniform(-20, 20)) if k == 0 else rng.uniform(-20, 20))
    t.poke32(SHIPS, ship)
    t.poke32(SHIPS + 4, ship)
    c = _Calls(t)
    r = c.replace
    r(A['stage_bar_set'], 'p', tag=1)
    r(A['njPushMatrixEx'], '', tag=2)
    r(A['njPopMatrixEx'], '', tag=3)
    r(A['njTranslate'], 'ifff', tag=4)
    r(A['njRotateZ'], 'ii', tag=5)
    r(A['njCalcPointEx'], 'p-', tag=6, mem=((0, 3, 0, 4),), put=((1, _words(rng)),))
    r(A['snd_shot_play'], 'pi', tag=7, mem=((0, 3, 0, 4),))
    r(A['snd_midi_play'], 'pi', tag=8)
    r(A['kill_fx_b'], 'ipppfi', tag=9, mem=((2, 3, 0, 4), (3, 3, 0, 4)))
    r(A['bullet_burst_b'], 'ppiff', tag=10, mem=((0, 3, 0, 4), (1, 3, 0, 4)))
    r(A['fork_ctl_make'], '', tag=11)
    r(A['players_dec_26'], '', tag=12)
    r(A['task_end'], 'p', tag=13)
    r(A['wide_shot_fire'], 'if', tag=14)
    r(A['satellite_make'], 'pii', tag=15)
    r(A['aim_player_index'], 'p', ret=rng.choice((0, 1)), tag=16)
    r(A['shot_pair_fire'], 'ipff', tag=17, mem=((1, 3, 0, 4),))
    r(A['wisp_aim_a'], 'fipi', tag=18)
    r(A['piece_spawn'], 'cppff', tag=19)
    r(A['aim_angle'], 'ip', ret=rng.choice((0x123, 0x7F00, 0x40)), tag=20)
    r(A['angle_diff'], 'ii', ret=o.get('diff', (0, 5)[i % 2]), tag=21)
    r(A['motion_step'], 'iiipf', ret=rng.choice((0, 1)), tag=22)

    b = bytearray(0x18 + W)
    for k in range(0, len(b), 4):
        struct.pack_into('<f', b, k, rng.uniform(-30.0, 30.0))
    b[:0x18] = bytes(0x18)
    nodes = t.buf(0x14 * 12)
    for n in (7, 8):                                    # the nodes' objects, each with a model pointer
        obj = t.buf(0x40)
        t.poke32(nodes + 0x14 * n + 0x10, obj)
        t.poke32(obj + 4, rng.getrandbits(32) | 1)
    u = lambda off, fmt, *v: struct.pack_into(fmt, b, 0x18 + off, *v)
    get = lambda key, default: o.get(key, default)
    u(0x00, '<B', o['phase'])
    u(0x01, '<B', rng.getrandbits(8))
    u(0x03, '<B', get('step', rng.randint(0, 0xF)))
    u(0x04, '<B', get('level', i % 5))
    u(0x05, '<B', get('ending', 0))
    u(0x06, '<B', o.get('tick', 5))
    u(0x08, '<B', o['state'])
    u(0x09, '<B', get('delay', rng.randint(0, 0x30)))
    u(0x0A, '<B', get('dead_a', 0))
    u(0x0B, '<B', get('dead_b', 0))
    u(0x0C, '<B', get('landed', i % 2))
    u(0x0E, '<H', get('time', rng.randint(0, 0x700)))
    u(0x10, '<B', get('sub', 0))
    u(0x14, '<i', get('swing', rng.randint(0, 0x5000)))
    u(0x18, '<i', rng.randint(-0x8000, 0x8000))
    u(0x1C, '<i', get('spin_rate', rng.randint(0, 0x100)))
    u(0x24, '<i', get('spin_to', rng.randint(0x40, 0x200)))
    u(0x28, '<i', get('turn_rate', (-0xC0, -0xBE, 0, 0xBE, 0xC0, 0xC1)[i % 6]))
    u(0x2C, '<f', rng.uniform(-1, 1))
    u(0x30, '<H', get('wait', 0))
    u(0x32, '<B', get('shot_n', rng.randint(0, 40)))
    u(0x33, '<B', get('shot_k', rng.randint(0, 5)))
    u(0x34, '<i', get('curve', rng.randint(0, 0x9000)))
    u(0x40, '<3f', get('x', rng.uniform(-20, 20)), get('y', rng.uniform(-40, 30)), rng.uniform(-20, 20))
    u(0x4C, '<3f', rng.uniform(-1, 1), get('vy', rng.uniform(-0.3, 0.3)), rng.uniform(-1, 1))
    u(0x58, '<B', rng.randint(0, 1))
    u(0x59, '<B', get('mdone', i % 2))
    u(0x5A, '<B', rng.randint(0, 2))
    u(0x5C, '<f', rng.uniform(0, 50))
    u(0x70, '<i', rng.randint(-0x8000, 0x8000))
    u(0x78, '<I', nodes)
    u(0x7C, '<H', get('kind', rng.getrandbits(16)))
    u(0xBC, '<H', get('kind', rng.getrandbits(16)))
    u(0x84, '<H', get('hp_a', rng.randint(1, 400)))
    u(0xC4, '<H', get('hp_b', rng.randint(1, 400)))
    b[0x18 + 0x7F] = rng.getrandbits(8)
    b[0x18 + 0xBF] = rng.getrandbits(8)
    return [t.bytes(bytes(b)) + 0x18]


boss_side_update.calls = len(CASES)
