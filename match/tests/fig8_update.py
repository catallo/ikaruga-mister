"""tests for match/src/fig8_update.c (tools/difftest.py; match/GUIDE.md says how they are written). The controller's work
(0x4608 bytes after its 0x18-byte header, with a model node table at +0x604) is built per call from CASES (a phase and
what its counters, hit points and flags are set to), the rest junk. What the update calls (the stage's events, the timer,
the bursts, the sounds, the bullets, the motion steps, the controller's other steps) is a recorder (_Calls) noting its
arguments and giving back what the case chooses; njCos, rand16, rand_f run as the game's own."""
import random
import struct

from model import _Calls
from common import ARENA

W = 0x4608
STAGE_FLAGS = 0x8C1E7D50        # stage_state_q +0x2C: bit 2: the level goes up
SHIPS = 0x8C1E7E88
SETTING = 0x8C174E18
RAND_SEED = 0x8C174E90
A = dict(stage_bar_set=0x8C08FF98, boss_timer_create=0x8C08FBA0, bullet_burst_b=0x8C08BE38, snd_shot_play=0x8C07E1B0,
         stage_objs_a=0x8C0C509C, stage_objs_b=0x8C0C510C, wave_burst_make=0x8C0C5930, loop_wrap_step=0x8C0C5058,
         fig8_step=0x8C0C66FC, fig8_ring_step=0x8C0C5E2C, step_6bac=0x8C0C6BAC, fig8_spark_make=0x8C0C9D24,
         motion_step=0x8C07CC64, snd_midi_stop=0x8C07DE1C, snd_midi_play_wait=0x8C07DF58, snd_midi_play=0x8C07DD44,
         snd_shot_stop=0x8C07E328, players_dec_26=0x8C08260C, bonus_keep_set=0x8C08EEA8, bullet_create=0x8C08B5FC,
         boss_blast_create=0x8C08EE58, polar_point=0x8C0796E0)
UNREACHED = {'fig8_update': 'the switch\'s test for a phase below 0 (8C0C723E, 8C0C7242) never holds: the phase is a byte the game zero-extends; '
                            'the side loop\'s first test (8C0C76B0, i = 0 below 2: its exit 8C0C76B6) never fails'}
SIGS = {}
NEG = 0xFFFFFFFF


def _cases():
    c = [(0, dict(diff=d)) for d in (0, 1, 2, 3)]
    c += [(0, dict(diff=0, shows=(0, 0, 0))), (0, dict(diff=1, shows=(1, 1, 1)))]
    c += [(1, dict(timer=t)) for t in (0, 29, 30, 31, 0xFFFF)]
    # phase 2: the arms: done, hit points
    for done in ((1, 1, 1, 1), (0, 0, 0, 0), (1, 0, 1, 0), (0, 1, 0, 1), (1, 1, 1, 0)):
        for hp in ((0,) * 9, (5,) * 9, (0, 5, 0, 5) + (0,) * 5):
            c.append((2, dict(done=done, hp=hp, f5=0)))
    c += [(2, dict(done=(0, 0, 0, 0), hp=(0,) * 9, f5=1)), (2, dict(done=(1, 1, 1, 1), hp=(0,) * 9, f5=1)),
          (2, dict(done=(0, 0, 0, 0), hp=(0,) * 9, f5=0, shows=(1, 1, 1))),
          (2, dict(done=(1, 1, 1, 1), hp=(0,) * 9, f5=0, shows=(1, 1, 1)))]
    c += [(2, dict(done=(0, 1, 1, 1), hp=(5,) * 9, f5=0)), (2, dict(done=(0, 0, 0, 0), hp=(0,) * 9, f5=2)), (5, dict(mark=1, side_done=(0, 0), hp=(0,) * 9, f5=2)),
          (8, dict(f5=2, hp=(0,) * 9))]
    c += [(3, {}), (3, dict(f4=1)), (3, dict(shows=(0, 0, 0)))]
    for ang in (0, 0x1000, 0x7F7F, 0x7F80, 0x7F00, 0x8000, 0x9000, 0x7EFF):
        c.append((4, dict(angle=ang)))
    # phase 5: the mark, the sides
    for mark in (0, 1, 2, 3):
        for sd in ((0, 0), (1, 1), (1, 0), (0, 1)):
            for hp in ((0,) * 9, (5,) * 9, (0, 0, 0, 0, 0, 0, 5, 0, 0), (0, 0, 0, 0, 0, 5, 0, 0, 0)):
                c.append((5, dict(mark=mark, side_done=sd, hp=hp, f5=0)))
    c += [(5, dict(mark=1, side_done=(0, 0), hp=(0,) * 9, f5=1)), (5, dict(mark=2, side_done=(1, 1), hp=(0,) * 9, f5=1)),
          (5, dict(mark=0, side_done=(1, 1), hp=(0,) * 9, f5=0, shows=(1, 1, 1))),
          (5, dict(mark=0, side_done=(1, 0), hp=(0,) * 9, f5=0, shows=(1, 1, 1)))]
    c += [(6, {}), (6, dict(shows=(0, 0, 0))), (6, dict(f4=1, diff=0)), (6, dict(diff=1)), (6, dict(diff=2)), (6, dict(diff=3))]
    for ang in (0x380, 0x300, 0x3FF, 0x400, 0x1000, 0x7F7F, 0x7F80, 0x9000):
        for md in (0, 1):
            c.append((7, dict(angle=ang, mdone=md)))
    c += [(8, dict(f5=1)), (8, dict(f5=0, hp=(0,) * 9)), (8, dict(f5=0, hp=(5,) * 9)), (8, dict(f5=0, hp=(0, 0, 0, 0, 0, 0, 0, 0, 1)))]
    c += [(9, dict(port=-1)), (9, dict(port=3)), (9, dict(port=0))]
    for t in (0, 1, 2, 3, 4, 6, 7, 0x96, 0xB3, 0xB4, 0xB5, 0x12B, 0x12C, 0x12D, 0x129, 0x12A, 0x2, 0x100, 0x1FF):
        c.append((10, dict(timer=t)))
    c += [(11, {}), (200, {}), (255, {})]
    # the tail: the level, the motion, the arms' loop
    for fl in (0, 4, 6, 2):
        for lv in (0, 3, 4, 5):
            c.append((11, dict(f4=1 if fl & 4 else 0, level=lv, stage_flag=fl)))
    for st in (0, 1, 2):
        for ld in (0, 1):
            c.append((11, dict(arm_state=st, loop_done=ld)))
            c.append((10, dict(arm_state=st, loop_done=ld, timer=3)))
    return c


CASES = _cases()


def _index(t, name):
    for s in range(len(CASES) + 64):
        if random.Random(s * 7919 + len(name)).getstate() == t.rng.getstate():
            return s
    return 0


def _fakes(t, c, o, pts, mdone, ldone, port):
    r = c.replace
    r(A['stage_bar_set'], 'p', tag=1)
    r(A['boss_timer_create'], 'pppi', tag=2)
    r(A['bullet_burst_b'], 'b12b12cff', tag=3)
    r(A['snd_shot_play'], '-i', tag=4)
    r(A['stage_objs_a'], '', tag=5)
    r(A['stage_objs_b'], '', tag=6)
    r(A['wave_burst_make'], 'pc', tag=7)
    r(A['loop_wrap_step'], 'fcip', ret=ldone, tag=8)
    r(A['fig8_step'], 'p', tag=9)
    r(A['fig8_ring_step'], 'p', tag=10)
    r(A['step_6bac'], 'p', tag=11)
    r(A['fig8_spark_make'], 'pcpiff', tag=12, mem=((2, 3, 0, 4),))
    r(A['motion_step'], 'ciipf', ret=mdone, tag=13)
    r(A['snd_midi_stop'], 'c', tag=14)
    r(A['snd_midi_play_wait'], 'ch', tag=15)
    r(A['snd_midi_play'], 'ph', tag=16)
    r(A['snd_shot_stop'], 'c', tag=17)
    r(A['players_dec_26'], '', tag=18)
    r(A['bonus_keep_set'], 'c', tag=19)
    r(A['bullet_create'], 'i--iifff', tag=20, mem=((1, 3, 0, 4), (2, 3, 0, 4)))
    r(A['boss_blast_create'], 'ppf', tag=21)
    r(A['polar_point'], 'fi-', tag=22, put=((1, pts),))


def fig8_update(t):
    t.ret = None
    i = _index(t, 'fig8_update')
    phase, o = CASES[i % len(CASES)]
    rng = t.rng
    t.poke32(RAND_SEED, rng.getrandbits(32))
    t.poke8(SETTING, o.get('diff', rng.randint(0, 2)))
    sf = o.get('stage_flag', rng.choice((0, 2, 4, 6)))
    t.poke8(STAGE_FLAGS, sf)
    ships = []
    for k in range(2):
        b = bytearray(rng.getrandbits(8) for _ in range(0x134))
        b[1] = rng.choice((0, 0x3E, 0xFF))
        ships.append(t.bytes(bytes(b)))
    t.poke32(SHIPS, ships[0])
    t.poke32(SHIPS + 4, ships[1])
    c = _Calls(t)
    pts = list(struct.unpack('<3I', struct.pack('<3f', *[rng.uniform(-12.0, 12.0) for _ in range(3)])))
    _fakes(t, c, o, pts, o.get('mdone', rng.randint(0, 1)), o.get('loop_done', rng.choice((0, 1, 5))), o.get('port', 0))
    b = bytearray(rng.getrandbits(8) for _ in range(W))
    for off in range(0, 0x1C0, 4):
        if rng.random() < 0.5:
            struct.pack_into('<f', b, off, rng.uniform(-30.0, 30.0))

    def s(off, fmt, *v):
        struct.pack_into(fmt, b, off, *v)

    s(0x00, '<B', phase)
    shows = o.get('shows', None)
    if shows is None:
        shows = tuple(rng.randint(0, 1) for _ in range(3))
    s(0x07, '<B', shows[0])
    s(0x09, '<B', shows[1])
    s(0x0A, '<B', shows[2])
    s(0x03, '<B', o.get('level', rng.randint(0, 5)))
    s(0x02, '<b', o.get('port', rng.choice((-1, 3))))
    s(0x05, '<B', o.get('f5', rng.randint(0, 1)))
    s(0x0C, '<H', o.get('timer', rng.randint(0, 0x1FF)))
    s(0x10, '<i', o.get('angle', rng.randint(0, 0x7000)))
    done = o.get('done', tuple(rng.randint(0, 1) for _ in range(4)))
    s(0x38, '<4B', *done)
    if phase == 2:
        s(0x3C, '<I', 0)
    s(0x13B, '<B', o.get('mark', rng.randint(0, 3)))
    sd = o.get('side_done', (rng.randint(0, 1), rng.randint(0, 1)))
    s(0x13C, '<2B', *sd)
    s(0x15C, '<H', rng.randint(0, 0x200))
    s(0x19C, '<B', o.get('mdone', 0))
    s(0x19D, '<B', rng.randint(0, 3))
    s(0x1A8, '<B', o.get('arm_state', rng.randint(0, 2)))
    hp = o.get('hp', tuple(rng.choice((0, 0, 3)) for _ in range(9)))
    for k in range(9):
        s(0x284 + 0x40 * k, '<H', rng.getrandbits(16))
        s(0x284 + 0x40 * k + 8, '<H', hp[k])
    # the model's node table at +0x604: 22 nodes of 0x14 bytes, each with an object (0x38 bytes) at +0x10
    nodes = bytearray(rng.getrandbits(8) for _ in range(22 * 0x14))
    for k in range(22):
        obj = t.bytes(bytes(rng.getrandbits(8) for _ in range(0x38)))
        struct.pack_into('<I', nodes, k * 0x14 + 0x10, obj)
    s(0x604, '<I', t.bytes(bytes(nodes)))
    work = t.bytes(bytes(0x18) + bytes(b)) + 0x18
    return [work]


fig8_update.calls = len(CASES)
