"""tests for match/src/burst_piece.c (tools/difftest.py; match/GUIDE.md says how they are written). A burst piece's work
(0x104 bytes, its task header before it) is built here: one call per case (ROUTINE.calls = len(CASES)): the burst at
no hit points, state 0 (the angle short of, past and at the ends; the swing's size; the sound port), state 1, states
2 and 3, the fall past stage position 13750 (arrived or not, hidden or not), both sides, the firing bolts (odd and even
ticks, both teams) and the debris. The stage event, the burst (piece_end_burst: its fifth stack argument is its n, its
float the speed), the sounds, the ring, the bolts, the debris and the task end are recorders noting their arguments and
what the points hold; njSin, njCos, the random numbers and the motion run as the game's (a bank 2 model 0 of five
motions is made)."""
import random
import struct

from common import ARENA
from model import _Calls

BANKS = 0x8C1E3C44
STAGE_POS = 0x8C1E7D64               # stage_state_q.pos (the float at +0x40 of the stage state)
RAND_SEED = 0x8C174E90
NFRAMES = 40
U = dict(stage_bar_set=0x8C08FF98, piece_end_burst=0x8C0C44F0, snd_shot_play=0x8C07E1B0, snd_shot_move=0x8C07E220,
         ring11_make=0x8C0C4460, task_end=0x8C079474, bolt_aim_c=0x8C09140C, debris_create_at=0x8C090FCC)
SIGS = {}


def _cases():
    r = random.Random(77)
    c = [dict(hp=0), dict(hp=0, state=1, flags=1), dict(hp=0, state=0, port=5)]
    for st in (0, 1, 2, 3, 0xFF):
        for ang in (0, 0x100, 0x2F3F, 0x2F40, 0x2F41, 0x2F80, 0x3000, 0x3F3F, 0x3F40, 0x3F41, 0x3F80, 0x7F7F, 0x7F80, 0x7F81,
                    0x7FFF, 0x8000, 0x10000, -0x100):
            c.append(dict(state=st, angle=ang, amp=r.choice((10.0, 15.0, 15.25, 40.0)), port=r.choice((-1, 5)),
                          flags=r.randint(0, 3), arrived=r.randint(0, 1), firing=r.randint(0, 1), tick=r.randint(0, 255)))
    # the fall: arrived, the stage's position, hidden or not
    for arr in (0, 1):
        for sp in (13749.0, 13750.0, 13750.5, 20000.0):
            for dead in (0, 1):
                c.append(dict(state=2, arrived=arr, stage=sp, dead=dead, angle=0x100, vy=r.choice((0.0, 0.5, -0.25))))
    # the bolts and the debris: ticks odd and even, teams, sides
    for tick in (0, 1, 2, 255, 0x81):
        for team in (0, 1, 2, 3):
            for fl in (0, 1):
                c.append(dict(state=r.choice((1, 2)), firing=1, tick=tick, team=team, flags=fl,
                              fire=r.choice((0x2000, 0x2200, -0x300, 0x7FFFF000))))
    c += [dict(state=2, firing=0, tick=3, port=-1), dict(state=2, firing=2, tick=1, port=7)]
    for _ in range(40):
        c.append(dict(state=r.randint(0, 2), angle=r.choice((0x2F40, 0x3000, 0x3F40, 0x7F80, r.randint(0, 0x9000))),
                      flags=r.randint(0, 255), firing=r.randint(0, 1), tick=r.randint(0, 255), team=r.randint(0, 255),
                      arrived=r.randint(0, 1), dead=r.randint(0, 1), port=r.choice((-1, 3, 5)),
                      stage=r.choice((100.0, 14000.0)), done=r.randint(0, 1)))
    return c


CASES = _cases()


def _index(t, name):
    """which call this is (the generator is seeded by it: tools/difftest.py)"""
    for s in range(len(CASES) + 64):
        if random.Random(s * 7919 + len(name)).getstate() == t.rng.getstate():
            return s
    return 0


def _bank2(t):
    """bank 2, model 0: five motions of NFRAMES frames"""
    r = t.rng
    motions = t.words([t.words([r.getrandbits(32), NFRAMES, r.getrandbits(32)]) for _ in range(5)])
    entry = struct.pack('<5I', r.getrandbits(32), r.getrandbits(32), r.getrandbits(32), r.getrandbits(32), motions)
    t.poke32(BANKS + 0x40 * 2 + 0x28, t.bytes(entry))


def burst_piece_update(t):
    t.ret = None
    o = CASES[_index(t, 'burst_piece_update') % len(CASES)]
    r = t.rng
    t.poke32(RAND_SEED, r.getrandbits(32))
    t.poke32(STAGE_POS, struct.unpack('<I', struct.pack('<f', o.get('stage', r.choice((100.0, 14000.0)))))[0])
    _bank2(t)
    c = _Calls(t)
    c.replace(U['stage_bar_set'], 'p', tag=1)
    c.replace(U['piece_end_burst'], 'ipb12b12if', tag=2)
    c.replace(U['snd_shot_play'], 'ph', tag=3, ret=o.get('snd', r.choice((5, 0xFFFFFFFF))), mem=((0, 3, 0, 4),))
    c.replace(U['ring11_make'], 'p', tag=4)
    c.replace(U['task_end'], 'p', tag=5)
    c.replace(U['bolt_aim_c'], 'fipi', tag=6, mem=((1, 3, 0, 4),))
    c.replace(U['debris_create_at'], 'fipi', tag=7, mem=((1, 3, 0, 4),))
    c.replace(U['snd_shot_move'], 'cp', tag=8, mem=((1, 3, 0, 4),))
    b = bytearray(r.getrandbits(8) for _ in range(0x104))
    b[0] = o.get('dead', r.randint(0, 1))
    struct.pack_into('<3f', b, 4, r.uniform(-30, 30), r.uniform(-40, 40), r.uniform(-5, 5))
    struct.pack_into('<ff', b, 0x10, r.uniform(-1, 1), o.get('vy', r.uniform(-1, 1)))
    b[0x2A] = o.get('team', r.randint(0, 255))
    struct.pack_into('<H', b, 0x30, o.get('hp', r.randint(1, 100)))
    b[0x68] = o.get('state', 0)
    b[0x69] = o.get('flags', r.randint(0, 255))
    b[0x6A] = r.randint(0, 3)
    b[0x6B] = o.get('arrived', r.randint(0, 1))
    b[0x6C] = o.get('done', r.randint(0, 1))
    b[0x6D] = r.randint(0, 4)
    b[0x6E] = r.randint(0, 3)
    struct.pack_into('<f', b, 0x70, r.choice((0.0, 1.0, r.uniform(0, NFRAMES), NFRAMES - 1.0, NFRAMES - 0.5)))
    b[0x74] = o.get('port', r.choice((-1, 4))) & 0xFF
    struct.pack_into('<f', b, 0x78, o.get('amp', r.choice((10.0, 40.0, 15.25))))
    b[0x6A] = o.get('firing', b[0x6A])
    b[0x7C] = o.get('tick', r.getrandbits(8))
    struct.pack_into('<i', b, 0x80, o.get('fire', r.randint(-0x8000, 0x8000)))
    struct.pack_into('<i', b, 0x88, r.randint(-0x20000, 0x20000))
    struct.pack_into('<i', b, 0x8C, o.get('angle', r.randint(0, 0x9000)))
    struct.pack_into('<i', b, 0x90, r.randint(-0x20000, 0x20000))
    return [t.bytes(bytes(0x18) + bytes(b)) + 0x18]


burst_piece_update.calls = len(CASES)
