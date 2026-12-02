"""tests for match/src/stage4_part.c (tools/difftest.py; match/GUIDE.md says how they are written). The part's work (0x380
bytes after its 0x18-byte header) is built from CASES: each of the calls takes the next (a state and what its fields,
the stage's place and the setting are set to), the rest of the work being junk (floats and words). What the update calls
(the part's start, the area task, the counter, the arms, the sounds, the timer, the bullets, the blast, the motion
step) is a recorder (_Calls) noting its arguments and giving back what the test chooses; njSin, njCos, rand16, rand_f,
__l_mods and motion_last run as the game's own (the model bank's motions are made)."""
import random
import struct

from model import _Calls
from common import ARENA

W = 0x380
BANKS = 0x8C1E3C44
STAGE_POS = 0x8C1E7D24 + 0x40
SETTING = 0x8C174E18
RAND_SEED = 0x8C174E90
FRAME_RUN = 0x8C174E04
A = dict(players_dec_26=0x8C08260C, stage4_part_init=0x8C0B8474, stage4_area_make=0x8C0B81D0, snd_shot_play=0x8C07E1B0,
         boss_count_make=0x8C0B852C, stage4_arm_make=0x8C0BCEF8, snd_midi_play=0x8C07DD44, boss_timer_create=0x8C08FBA0,
         snd_shot_stop=0x8C07E328, snd_midi_play_wait=0x8C07DF58, bonus_keep_set=0x8C08EEA8, bullet_create=0x8C08B5FC,
         boss_blast_create=0x8C08EE58, task_end=0x8C079474, motion_step=0x8C07CC64)
UNREACHED = {'stage4_part_update': 'the switch\'s test for a state below 0 (8C0B8574) never holds: the state is a byte the '
                                   'game zero-extends'}
SIGS = {}

# field name: (offset, struct format)
F = dict(z=(0x08, 'f'), tilt_x=(0x0C, 'i'), turn=(0x10, 'i'), tilt_z=(0x14, 'i'), count=(0x1E, 'H'), phase=(0x20, 'i'),
         ts=(0x24, 'B'), te=(0x25, 'B'), started=(0x2C, 'B'), motion=(0x2A, 'B'), drawn=(0x2B, 'B'), step41=(0x41, 'B'),
         guns=(0x3C, 'B'), pods=(0x3F, 'B'), mask=(0x4C, 'H'), limit=(0x50, 'i'), rate=(0x54, 'i'), slow=(0x58, 'B'),
         c42=(0x42, 'B'), open_a=(0x378, 'f'), mflags=(0x29, 'B'), px=(0x00, 'f'), py=(0x04, 'f'))


def _cases():
    c = [(0, {}), (1, {}), (21, {}), (255, {}), (20, {}), (20, dict(phase=3))]
    # state 2: the five ranges of the angle (the step is 12) and their edges
    for ph in (0, 5, 0x1FF3, 0x1FF4, 0x5FF3, 0x5FF4, 0x9FF3, 0x9FF4, 0xDFF3, 0xDFF4, 0xF000, 0x7000):
        c.append((2, dict(phase=ph)))
    for z in (22.4, 22.5, 22.6, 30.0):
        c.append((3, dict(z=z)))
    c += [(4, {}), (4, dict(turn=0x12345)), (4, dict(turn=5))]
    # state 5: the start (once), the angle's edges, the stage's place
    for started in (0, 1):
        for ph in (0x5400, 0x5401, 0x7000, 0x7FE5, 0x7FE6, 0x7FE7, 0x7FFF, 0x8000, 0x8001):
            c.append((5, dict(started=started, phase=ph, pos=4000.0)))
    for p in (4511.0, 4511.61621, 4511.7, 5000.0):
        c.append((5, dict(started=1, phase=0x8000, pos=p)))
    c += [(6, {}), (6, dict(setting=0))]
    for s in (0, 1, 2, 3):
        c.append((7, dict(phase=0x8000, setting=s)))
        c.append((7, dict(phase=0x7F00 + s, setting=s)))
    c += [(7, dict(phase=0xFFFF)), (7, dict(phase=0x7FFF)), (7, dict(phase=0x7FFE))]
    # state 8: the arms by their count: the three ranges, by the frame's low bits, and the end
    for n in range(0, 0x38):
        c.append((8, dict(c42=n, count=[0, 0x20, 0x40, 0x21, 0x60][n % 5])))
    for n in (0x35, 0x36, 0x37):
        c.append((8, dict(c42=n, count=0x40)))
    # state 9: the wait, the sound at 0x8000, the rise and fall, the end
    for n in (0, 0x1F, 0x20, 0x21):
        c.append((9, dict(count=n, phase=0x1000)))
    for ph in (0x7F00, 0x7EFF, 0x7F01, 0x8000, 0x8100, 0xFEFF, 0xFF00, 0xFF01, 0x1000, 0x3000):
        c.append((9, dict(count=0x30, phase=ph)))
    # state 10, 11, 12
    c += [(10, dict(motion=1, drawn=1)), (10, dict(motion=1, drawn=0)), (10, dict(motion=2, drawn=1)),
          (10, dict(motion=0, drawn=0))]
    for s41 in (2, 3, 0):
        for te in (0, 1):
            for pods, guns in ((0, 0), (1, 0), (0, 1), (2, 2)):
                c.append((11, dict(step41=s41, te=te, pods=pods, guns=guns)))
    c += [(12, dict(count=0x3C)), (12, dict(count=0x3D)), (12, dict(count=0)), (12, dict(count=0xFFFF)), (13, {})]
    # state 14: the stage's place against its three limits, the motion, the angle
    for pos in (4000.0, 4571.61621, 4571.7, 5186.69873, 5186.8, 5410.69873, 5410.8):
        for motion in (0, 3):
            c.append((14, dict(pos=pos, motion=motion, phase=0x8000)))
            c.append((14, dict(pos=pos, motion=motion, phase=0x7000)))
    for ph in (0x7FEC, 0x7FEB, 0x7FED, 0x7FFF, 0x8001):
        c.append((14, dict(pos=4000.0, motion=3, phase=ph)))
    c.append((15, {}))
    # state 16: the stepping of the rate toward the limit
    c += [(16, dict(te=1)), (16, dict(te=2))]
    for mask, count in ((7, 8), (7, 5), (0, 3), (1, 2), (1, 3)):
        for limit, rate in ((32, 5), (32, 32), (32, 40), (0, 0), (0, 3), (0, -3), (-5, 0), (-5, -5), (-5, -10), (1, 0),
                            (-1, 0), (32, -7)):
            c.append((16, dict(te=0, mask=mask, count=count, limit=limit, rate=rate)))
    c += [(17, {}), (18, {})]
    # state 19: the rate falling to 0, the end without blasts, the shots and the blast
    for slow in (0, 1):
        for rate in (5, -5, 0):
            for mask, count in ((7, 8), (7, 9), (0, 0x3D3)):
                c.append((19, dict(slow=slow, rate=rate, mask=mask, count=count)))
        for count in (0x3D3, 0x3D4, 0x3D5, 0x3D2):
            c.append((19, dict(slow=slow, mask=7, count=count)))
    for count in (0x1E, 0x1F, 0x20, 0x21, 0x22, 0x23, 0x24, 0x26, 0x320, 0x321, 0x31F, 0x31E, 0x3D4, 0x3D3, 0x400):
        c.append((19, dict(slow=1, mask=7, count=count)))
    for count in (0x20, 0x22, 0x3D4):
        c.append((19, dict(slow=1, mask=0xFFFF, count=count, rate=3)))
    c += [(8, dict(c42=0, count=0)), (21, {}), (0, {})]
    return c


CASES = _cases()


def _index(t, name):
    """which call this is (the generator is seeded by it: tools/difftest.py)"""
    for s in range(len(CASES) + 64):
        if random.Random(s * 7919 + len(name)).getstate() == t.rng.getstate():
            return s
    return 0


def _bank2(t):
    """bank 2, model 1: motion 1 of 20 to 200 frames (motion_last)"""
    ms = [t.words([t.rng.getrandbits(32), t.rng.randint(20, 200), t.rng.getrandbits(32)]) for _ in range(2)]
    model = struct.pack('<5I', 0, 0, 0, 0, 0) + struct.pack('<5I', 0, 0, 0, 0, t.words(ms))
    t.poke32(BANKS + 0x40 * 2 + 0x28, t.bytes(model))


def _fakes(t, c, port, mret):
    r = c.replace
    r(A['players_dec_26'], '', tag=1)
    r(A['stage4_part_init'], 'p', tag=2)
    r(A['stage4_area_make'], 'p', tag=3)
    r(A['snd_shot_play'], 'ph', ret=port, tag=4)
    r(A['boss_count_make'], 'p', tag=5)
    r(A['stage4_arm_make'], 'pcc', tag=6)
    r(A['snd_midi_play'], 'ph', tag=7)
    r(A['boss_timer_create'], 'pppi', tag=8)
    r(A['snd_shot_stop'], 'c', tag=9)
    r(A['snd_midi_play_wait'], 'ch', tag=10)
    r(A['bonus_keep_set'], 'c', tag=11)
    r(A['bullet_create'], 'i--iifff', tag=12, mem=((1, 3, 0, 4), (2, 3, 0, 4)))
    r(A['boss_blast_create'], 'ppf', tag=13)
    r(A['task_end'], 'p', tag=14)
    r(A['motion_step'], 'ciipf', ret=mret, tag=15)


def stage4_part_update(t):
    t.ret = None
    i = _index(t, 'stage4_part_update')
    state, o = CASES[i % len(CASES)]
    rng = t.rng
    t.poke32(RAND_SEED, rng.getrandbits(32))
    t.poke32(FRAME_RUN, rng.getrandbits(8))
    t.poke8(SETTING, o.get('setting', rng.randint(0, 3)))
    t.pokef(STAGE_POS, o.get('pos', rng.uniform(3000.0, 6000.0)))
    _bank2(t)
    c = _Calls(t)
    _fakes(t, c, rng.choice((5, 6, 0x85)), rng.choice((0, 1, 2)))
    b = bytearray(rng.getrandbits(8) for _ in range(W))
    for off in range(0, W, 4):
        if rng.random() < 0.6:
            struct.pack_into('<f', b, off, rng.uniform(-30.0, 30.0))
    for off in (0x0C, 0x10, 0x14, 0x20):
        struct.pack_into('<i', b, off, rng.randint(-0x20000, 0x20000))
    struct.pack_into('<i', b, 0x20, rng.randint(0, 0x8000))
    struct.pack_into('<H', b, 0x4C, rng.choice((0, 1, 3, 7)))
    struct.pack_into('<B', b, 0x1C, state)
    for k, v in o.items():
        if k in F:
            off, fmt = F[k]
            struct.pack_into('<' + fmt, b, off, v)
    return [t.bytes(bytes(0x18) + bytes(b)) + 0x18]


stage4_part_update.calls = len(CASES)
