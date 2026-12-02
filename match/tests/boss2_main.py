"""tests for match/src/boss2_main.c (tools/difftest.py; match/GUIDE.md says how they are written). The second boss's work
(0x7A8 bytes, its task header before it) is built here with the fields that steer the update set from a plan: each of the
25 calls takes the next case (a state and its counters), and the things every call goes through (the hurt count, the sway,
the shots, the motions' sounds) take their own turns with the call's number. Everything the update calls (sounds, matrix
calls, shots, pieces, motions, the parts' sparks, the opening move) is a recorder (_Calls) that notes its arguments and
gives back what the test chooses; njSin, njCos, rand16, rand_f and motion_last run as the game's own.

The update has one entry and 26 states, each reached only through its own value of the state byte, and the 33 places
that need a call of their own are more than 25: UNREACHED names that; match/try/boss2_wide.py runs the same test for 58
calls and reaches every instruction but the branch for a negative byte."""
import random
import struct

from model import _Calls, BANKS
from common import ARENA

W = 0x7A8
STAGE_FLAGS = 0x8C1E7D50        # stage_state_q +0x2C: bit 2 hurts the boss, bit 1 is set when a part is hit
RAND_SEED = 0x8C174E90
SHIPS = 0x8C1E7E88              # ships_q: the two ships' work
SHOTS_WAIT = (8, 12, 16, 20, 24)    # the frames between the shots, by how hurt it is (8C0E8170)

UNREACHED = {'boss2_update': 'the switch\'s test for a state below 0 (8C0A347E) never holds: the state is a byte the game '
                             'zero-extends'}

SIGS = {}
A = dict(stage_bar_set=0x8C08FF98, njPushMatrixEx=0x8C05A460, njPopMatrixEx=0x8C05A2DC, njTranslate=0x8C05D18C,
         njCalcPointEx=0x8C03C5E4, njSetMatrix=0x8C05AC4C, bullet_burst_a=0x8C08BCE8, ship_flash_burst=0x8C0A28D0,
         snd_shot_play=0x8C07E1B0, snd_shot_stop=0x8C07E328, snd_midi_play=0x8C07DD44, snd_midi_play_wait=0x8C07DF58,
         snd_shot_playing=0x8C07E754, boss_timer_create=0x8C08FBA0, boss2_flare_create=0x8C0A54E0,
         bolt_aim_b=0x8C0913E4, wisp_aim_a=0x8C091748, piece_spawn=0x8C08C4F4, aim_angle=0x8C094550,
         ship_seq_create=0x8C0A288C, ship_debris_emit=0x8C0A2504, ship_trail_calc=0x8C0A23F0,
         ship_part_a_update=0x8C0A2A14, ship_part_b_update=0x8C0A2C18, boss_blast_create=0x8C08EE58,
         players_dec_26=0x8C08260C, task_end=0x8C079474, bonus_keep_set=0x8C08EEA8, bullet_create=0x8C08B5FC,
         hud_point_turn=0x8C08FFE8, boss2_open=0x8C0A2E74, motion_step=0x8C07CC64)

# (frame, step) of the first two parts' motions, and of the second two's: every value the sounds look for, a miss, a stop
B_COMBOS = [(1.0, 1.0), (32.0, 1.0), (90.0, 1.0), (115.0, 1.0), (7.0, 1.0), (119.0, -1.0), (70.0, -1.0),
            (65.0, -1.0), (5.0, -1.0), (3.0, -1.0), (1.0, 0.0)]
D_COMBOS = [(1.0, 1.0), (80.0, 1.0), (92.0, 1.0), (100.0, 1.0), (5.0, 1.0), (115.0, -1.0), (100.0, -1.0),
            (88.0, -1.0), (10.0, -1.0), (1.0, -1.0), (7.0, -1.0), (1.0, 0.0)]
# (level, level to): equal, climbing, climbing to within a step, falling, falling to within a step
LEVELS = [(1.0, 1.0), (2.0, 2.5), (2.495, 2.5), (2.0, 1.0), (1.005, 1.0)]

# the cases: (state, fields). 'timer' etc. are the work's; 'open' is what the opening move answers; 'hits' is
# 'a', 'b' or 'ab' (the parts whose stage event has started and are not yet done); 'swing', 'round', 'drift', 'y' set
# the state's own counters. The first 25 are the ones that reach most; the rest are the other ways through.
CASES = [
    (0, dict(open=1)),                                      # the opening starts and ends at once
    (2, dict()),                                            # the flares, the timer, then the wait
    (3, dict(timer=0x3C)),                                  # the wait ends
    (4, dict()),
    (5, dict(timer=7, limit=5, next=6)),                    # the wait of state 4 ends
    (6, dict()),
    (7, dict(mend=1)),
    (8, dict()),                                            # the first spiral, from the left (angle 0xA00)
    (9, dict(timer=0x80)),                                  # the second angle
    (9, dict(timer=0xC0)),                                  # the right side's sound and shots
    (10, dict()),
    (11, dict(timer=0x1FF)),                                # the right side's sparks, and the end
    (12, dict()),
    (13, dict(mend=1)),
    (14, dict()),
    (15, dict(swing=0x7F80)),                               # the sway ends
    (16, dict(rand=[3])),                                   # the sparks' first point 3 of 0 to 3: all four lengths of loop
    (17, dict(timer=0x180, rand=[2, 3])),                                # both sides at once
    (18, dict()),
    (19, dict(swing=0x7F80, round=1)),                      # the second round: on to the end
    (20, dict(timer_end=1, hits='a')),                      # past the states that find a part hit
    (21, dict(drift=0.2)),
    (22, dict(drift=0.5, y=121.0)),                         # off the top: state 25
    (5, dict(hits='ab', timer=7, limit=5)),                 # both parts done: state 23 and 24 from the start
    (25, dict()),
    # the other ways through (past 25 calls: match/try/boss2_wide.py)
    (9, dict(timer=0xFF)),                                  # the right side, and its end
    (17, dict(timer=0x200)),                                # the end
    (19, dict(swing=0x7F80, round=0)),                      # the first round: back to state 6
    (24, dict(timer=0x1E, parts=0)),
    (24, dict(timer=0x5A, parts=0)),
    (24, dict(timer=0x96, parts=0)),
    (24, dict(timer=0xD2, parts=0)),
    (24, dict(timer=0xB4, parts=0)),
    (1, dict(open=0)),
    (3, dict(timer=0)),
    (7, dict(mend=0)),
    (9, dict(timer=0x100)),
    (9, dict(timer=0x40)),
    (11, dict(timer=0x80)),
    (13, dict(mend=0)),
    (17, dict(timer=0x40)),
    (17, dict(timer=0x1C0)),
    (17, dict(timer=0x100)),
    (22, dict(drift=0.1, y=5.0)),
    (24, dict(timer=0x1E, parts=1)),
    (24, dict(timer=0x5A, parts=1)),
    (24, dict(timer=0x96, parts=1)),
    (24, dict(timer=0xD2, parts=1)),
    (24, dict(timer=4, parts=3)),
    (9, dict(timer=0xFE)),
    (20, dict(timer_end=0)),                                # the fight goes on
    (9, dict(timer=0x01)),                                  # left side, no shot this frame
    (9, dict(timer=0x41)),                                  # right side, no shot this frame
    (19, dict(swing=0x1000, round=0)),
    (15, dict(swing=0x1000)),
    (21, dict()),
    (30, dict()),                                           # a state past the last
    (7, dict(mend=0, shots=1, hits='a')),                   # the shot at the right side's gun; the first part done
    (7, dict(mend=0, shots=3, hits='b')),                   # aimed true; the second part done
    (7, dict(mend=0, shots=2, hits='a')),
    (7, dict(mend=0, shots=0, hits='b')),
    (7, dict(mend=0, shots=1)),
]

CALL_RNG = {}


def _index(t, name):
    """which call this is (the generator is seeded by it: tools/difftest.py)"""
    for s in range(64):
        if random.Random(s * 7919 + len(name)).getstate() == t.rng.getstate():
            return s
    return 0


def _case(i):
    return CASES[i % len(CASES)]


def _seed(rng, lows):
    """a seed of rand16 whose first results have these low two bits (the others' are the generator's own)"""
    while True:
        seed = rng.getrandbits(32)
        s, ok = seed, True
        for want in lows:
            x = (s * 4 + 2) & 0xFFFFFFFF
            s = ((x * (x + 1)) & 0xFFFFFFFF) >> 2
            ok &= (s & 3) == want
        if ok:
            return seed


def _put(t, addr, fmt, *v):
    struct.pack_into(fmt, t.mem, addr - ARENA, *v)


def _bank4(t):
    """bank 4, model 0: three motions of 20 to 200 frames (motion_last)"""
    ms = [t.words([t.rng.getrandbits(32), t.rng.randint(20, 200), t.rng.getrandbits(32)]) for _ in range(3)]
    model = struct.pack('<5I', 0, 0, 0, 0, t.words(ms))
    t.poke32(BANKS + 0x40 * 4 + 0x28, t.bytes(model))


def _fakes(t, c, ret_open=0, ret_motion=0, port=5, angle=0x1234):
    """what the update calls: recorders that note the arguments (what a stack pointer points to, not the pointer)"""
    r = c.replace
    vals = [t.rng.uniform(-20.0, 20.0) for _ in range(3)]
    words = list(struct.unpack('<3I', struct.pack('<3f', *vals)))
    vals = [t.rng.uniform(-20.0, 20.0) for _ in range(3)]
    words2 = list(struct.unpack('<3I', struct.pack('<3f', *vals)))
    r(A['stage_bar_set'], 'p', tag=1)
    r(A['njPushMatrixEx'], '', tag=2)
    r(A['njPopMatrixEx'], '', tag=3)
    r(A['njTranslate'], 'ifff', tag=4)
    r(A['njCalcPointEx'], 'p-', tag=5, put=((1, words),))
    r(A['njSetMatrix'], 'ip', tag=6)
    r(A['bullet_burst_a'], '--', tag=7, mem=((0, 3, 0, 4), (1, 3, 0, 4)))
    r(A['ship_flash_burst'], 'pi', tag=8)
    r(A['snd_shot_play'], 'pi', ret=port, tag=9)
    r(A['snd_shot_stop'], 'c', tag=10)
    r(A['snd_midi_play'], 'pi', tag=11)
    r(A['snd_midi_play_wait'], 'ii', tag=12)
    r(A['snd_shot_playing'], 'ci', ret=port ^ 1, tag=13)
    r(A['boss_timer_create'], 'pppi', tag=14)
    r(A['boss2_flare_create'], 'i-', tag=15, mem=((1, 3, 0, 4),))
    r(A['bolt_aim_b'], 'fi-i', tag=16, mem=((1, 3, 0, 4),))
    r(A['wisp_aim_a'], 'fipi', tag=17)
    r(A['piece_spawn'], 'cppff', tag=18)
    r(A['aim_angle'], 'ip', ret=angle, tag=19)
    r(A['ship_seq_create'], 'pii', tag=20)
    r(A['ship_debris_emit'], 'fpi', tag=21)
    r(A['ship_trail_calc'], 'p', tag=22)
    r(A['ship_part_a_update'], 'pi', tag=23)
    r(A['ship_part_b_update'], 'pi', tag=24)
    r(A['boss_blast_create'], 'ppf', tag=25)
    r(A['players_dec_26'], '', tag=26)
    r(A['task_end'], 'p', tag=27)
    r(A['bonus_keep_set'], 'i', tag=28)
    r(A['bullet_create'], 'i--iifff', tag=29, mem=((1, 3, 0, 4), (2, 3, 0, 4)))
    r(A['hud_point_turn'], 'p-', tag=30, put=((1, words2),))
    r(A['boss2_open'], 'p', ret=ret_open, tag=31)
    r(A['motion_step'], 'iiipf', ret=ret_motion, tag=32)


def _work(t, fields):
    """the boss's work (0x7A8 bytes after its 0x18-byte header): floats everywhere, then the fields (offset, format,
    values); returns the work's address"""
    rng = t.rng
    b = bytearray(0x18 + W)
    for o in range(0, len(b), 4):
        struct.pack_into('<f', b, o, rng.uniform(-30.0, 30.0))
    b[:0x18] = bytes(0x18)
    for off, fmt, *v in fields:
        struct.pack_into(fmt, b, 0x18 + off, *v)
    return t.bytes(bytes(b)) + 0x18


def boss2_update(t):
    t.ret = None
    i = _index(t, 'boss2_update')
    state, o = _case(i)
    rng = t.rng
    _bank4(t)
    t.poke32(RAND_SEED, _seed(rng, o['rand']) if 'rand' in o else rng.getrandbits(32))
    flag4 = i % 3 != 0
    t.poke8(STAGE_FLAGS, 4 if flag4 else rng.choice((0, 2)))
    ships = t.bytes(bytes(rng.getrandbits(8) for _ in range(0x100)))
    t.poke32(SHIPS, ships)
    t.poke32(SHIPS + 4, ships + 0x80)
    c = _Calls(t)
    _fakes(t, c, ret_open=o.get('open', 0), ret_motion=rng.choice((0, 1)), port=rng.choice((5, 6)),
           angle=rng.choice((0x1234, 0x7F00, 0x40)))
    hurt = i % 5
    hurt_now = hurt + 1 if flag4 and hurt < 4 else hurt
    level, level_to = LEVELS[i % len(LEVELS)]
    frame_b, step_b = B_COMBOS[i % len(B_COMBOS)]
    frame_d, step_c = D_COMBOS[i % len(D_COMBOS)]
    hits = o.get('hits') or ('', 'a', 'b', '')[i % 4]
    if not 5 <= state < 0x14 and not o.get('hits'):
        hits = ('', 'a', 'b', '')[i % 4]
    parts = o.get('parts', i % 16)
    obj, rec_a, rec_b = t.buf(0x80), t.buf(8), t.buf(8)
    # a part is hit when its event has started (start 0) and it is not done; both done ends the fight (state 23)
    done_a, done_b = (0 if hits in ('a', 'ab') else 1), (0 if hits in ('b', 'ab') else 1)
    if hits == 'a':
        done_b = 0
    if hits == 'b':
        done_a = 0
    start_a = 0 if hits in ('a', 'ab') else rng.randint(1, 100)
    start_b = 0 if hits in ('b', 'ab') else rng.randint(1, 100)
    f = [(0x00, '<B', 0), (0x01, '<B', 0),
         (0x04, '<B', done_a), (0x05, '<B', done_b),
         (0x06, '<B', state), (0x07, '<B', o.get('next', rng.choice((6, 10, 12, 0x14)))),
         (0x08, '<B', rng.randint(0, 2)), (0x09, '<b', rng.choice((0, 1, 2))), (0x0A, '<B', o.get('mend', 0)),
         (0x0B, '<B', rng.randint(0, 1)), (0x0C, '<B', rng.randint(0, 1)), (0x0D, '<B', o.get('round', 0)),
         (0x0E, '<B', 0), (0x0F, '<B', hurt), (0x10, '<b', -1 if i % 2 else 3), (0x12, '<h', 0x105),
         (0x14, '<B', parts & 1), (0x15, '<B', parts >> 1 & 1), (0x94, '<B', parts >> 2 & 1),
         (0x95, '<B', parts >> 3 & 1),
         (0x114, '<B', 0), (0x115, '<B', o.get('timer_end', 0)), (0x116, '<B', o.get('shots', i % 4)),
         (0x118, '<h', SHOTS_WAIT[hurt_now] - 1 if o.get('shots', i % 4) != 3 or 'shots' in o else 3),
         (0x11A, '<H', o.get('timer', rng.randint(0, 0x1FF))), (0x11C, '<H', o.get('limit', rng.randint(0, 0x200))),
         (0x120, '<3f', rng.uniform(-9, 9), o.get('y', rng.uniform(5.0, 20.0)), rng.uniform(-20, 0)),
         (0x13C, '<f', o.get('drift', rng.uniform(0.0, 0.6))),
         (0x148, '<f', frame_b), (0x15C, '<f', step_b), (0x150, '<f', frame_d), (0x160, '<f', step_c),
         (0x158, '<f', rng.choice((0.0, 1.0, 2.0))), (0x16C, '<2f', level, level_to),
         (0x174, '<i', rng.randint(0, 0x10000)), (0x178, '<i', o.get('swing', rng.randint(0, 0x7000))),
         (0x17C, '<i', rng.randint(-0x8000, 0x8000)), (0x180, '<i', rng.randint(-0x8000, 0x8000)),
         (0x184, '<2B', rng.randint(0, 5), rng.randint(0, 5)),
         (0x1D6, '<B', rng.getrandbits(8) & ~1 | (i // 4) % 2), (0x216, '<B', rng.getrandbits(8) & ~1 | (i // 4 + 1) % 2),
         (0x1DC, '<H', start_a), (0x21C, '<H', start_b),
         (0x354, '<I', obj)]
    work = _work(t, f)
    _put(t, obj + 0x4C, '<I', rec_a)
    _put(t, obj + 0x60, '<I', rec_b)
    return [work]


def boss2_open(t):
    """the opening move, one case at a time (state 0 to 3 and past it, the counters on each side of their limits)"""
    t.ret = 'r0'
    i = _index(t, 'boss2_open')
    rng = t.rng
    _bank4(t)
    c = _Calls(t)
    c.replace(A['snd_midi_play'], 'pi', tag=1)
    c.replace(A['snd_midi_play_wait'], 'ii', tag=2)
    cases = [(0, 0, 0), (1, 0, 0), (1, 0x3FC0, 0), (1, 0x3FBF, 0x7F00), (2, 0x7800, 0x7F00), (2, 0x7000, 0),
             (3, 0x7FF0, 0), (3, 0x7000, 0x7F80), (3, 0x7FFF, 0x7F00), (4, 0, 0x7F00), (3, 0x7EFF, 0x7EFF),
             (2, 0x7FFF, 0x7FFF), (3, 0x7F00, 0), (1, 0x4000, 0), (2, 0x8000, 0x7EFF), (0, 5, 5)]
    state, ot, ot2 = cases[i % len(cases)]
    f = [(0x06, '<B', 0), (0x186, '<B', state), (0x188, '<i', ot), (0x18C, '<i', ot2)]
    return [_work(t, f)]


boss2_update.calls = len(CASES)      # one call per case: the 26 states and their ways through need more than 25
