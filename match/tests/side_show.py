"""tests for match/src/side_show.c (tools/difftest.py; match/GUIDE.md says how they are written). The show's task work
(0x2C bytes, its header before it) is built from a plan: each call takes the next case (a state, the frame count, the
counters, the stage setting, and what the random numbers give). What the show calls to make things (zaps, falling parts,
drops, sways, the pairs of zaps, the end of the task) is a recorder (_Calls) that notes the words and bytes the show
sets in each record (not the words it leaves to the stack); the swing and the random numbers run as the game's own.
The show has 8 states with many paths: more than 25 calls reach all of it, one call by each case."""
import random
import struct

from model import _Calls

SETTING = 0x8C174E18
RAND_SEED = 0x8C174E90
FRAME = 0x8C200DF4
A = dict(zap_make=0x8C0B0DC0, zap_pair_make=0x8C0B0F00, fall_make=0x8C0AC7E8, falling_b_make=0x8C0B1DCC,
         drop_make=0x8C0ADDEC, zap_sway_make=0x8C0B0780, task_end=0x8C079474)

UNREACHED = {'side_show_update': 'the state byte is unsigned, so the switch'"'"'s test for a negative state (8C0B110A) never holds'}

CASES = []


def case(**k):
    k.setdefault('timer', 1)            # not a fourth frame: state 1's first part is skipped unless asked for
    CASES.append(k)


# state 0: the ladder of zaps at 0x40, 0x50 ... 0xD0; not between, not outside; the end past 0x140
for tt in (0x40, 0x50, 0x90, 0xD0, 0x45, 0x30, 0xE0, 0xD1, 0x140, 0x141):
    case(state=0, t=tt)
# state 1, the first part: the side flips and the stage setting 2 picks the kind by the phase and the count
for setting in (2, 0, 1):
    for phase in (0, 1, 2, 3):
        for cnt in (2, 3, 6, 9):
            case(state=1, t=1, timer=0, count=cnt, phase=phase, setting=setting, flip=(cnt + phase) & 1)
for ph in (2, 3):
    for cnt in (4, 5, 6, 8, 11):
        case(state=1, t=1, timer=4, count=cnt, phase=ph, setting=0, flip=cnt & 1)
case(state=1, t=1, timer=0, count=5, phase=4, setting=2, nokind=1)   # the kind byte is left unset
case(state=1, t=1, timer=0, count=12, phase=1, setting=1)         # too many parts
case(state=1, t=1, timer=3, count=3, phase=1, setting=1)          # not a fourth frame
# state 1, the zaps every 16 frames: past 0x4F (the swing), the first one at 0x50, then not; the random flip before
for tt in (0x50, 0x60, 0x70, 0x10, 0x20, 0x30, 0x40):
    for phase in (0, 3):
        case(state=1, t=tt, phase=phase, setting=(tt >> 4) % 3, n=tt & 1, span=(5.0 if tt & 0x20 else -2.0), dir=phase & 1,
             seed=('lo3', 0 if tt & 0x20 else 1))
case(state=1, t=0x10, phase=2, setting=0, n=0, span=9.0, dir=1, seed=('lo3', 0))
case(state=1, t=0x20, phase=1, setting=1, n=3, span=0.0, dir=0, seed=('lo3', 0))
case(state=1, t=0x50, phase=4, setting=0, n=0, span=9.0, dir=0)     # the end
case(state=1, t=0x70, phase=4, setting=1, n=2, span=0.0, dir=1)
case(state=1, t=0x7F, phase=3, setting=1, timer=1, count=5)        # the phase turns to 4
case(state=1, t=0x7F, phase=1, setting=0, timer=2, count=5)
case(state=1, t=0xFF, phase=0, setting=2, timer=5, count=5)
# state 2: the drops from 0x40 to 0xD0 every 16 frames, both sides; the zaps with them
for tt in (0x40, 0x50, 0x60, 0xD0, 0xE0, 0xD1, 0x30, 0x45, 0x141, 0x140, 0x20):
    case(state=2, t=tt, span=50.0, pos=3.0)
# state 3: set up, by the setting
for setting in (0, 1, 2):
    case(state=3, t=7, setting=setting, dir=setting & 1)
# state 4: the zaps and parts every 16 frames, up to 21 times; the random turn
for n_, cnt, turn, seed in ((0, 20, 0, None), (3, 20, 3, ('rf', 0)), (5, 7, 0, ('rf', 1)), (6, 0, 1, ('rf', 1)), (9, 20, 2, ('rf', 0)),
                            (0, 3, 3, None), (2, 3, 0, None), (20, 3, 1, ('rf', 1)), (21, 3, 1, None), (12, 3, 3, None)):
    case(state=4, t=0x30, n=n_, count=cnt, turn=turn, span=(7.0 if n_ & 1 else -1.0), dir=n_ & 1, seed=seed)
case(state=4, t=0x30, n=2, turn=3, seed=('rf0', 0))
case(state=4, t=0x31, n=21, turn=1)
case(state=4, t=0x31, n=4, turn=1)
case(state=4, t=0, n=19, turn=3, span=3.0)
# state 5: the wait
for tt in (0x6E, 0x6F, 0x10, 0x200):
    case(state=5, t=tt, n=7)
# state 6: four rows
for n_ in (0, 1, 2, 3, 4, 5):
    case(state=6, t=0x20, n=n_)
case(state=6, t=0x21, n=0)
case(state=6, t=0x21, n=4)
# state 7: the sways at 60
for tt in (60, 59, 61):
    case(state=7, t=tt, span=1.0)
for st in (8, 9, 200):
    case(state=st, t=5)


def _index(t, name):
    """which call this is (the generator is seeded by it: tools/difftest.py)"""
    for s in range(512):
        if random.Random(s * 7919 + len(name)).getstate() == t.rng.getstate():
            return s
    return 0


def _rand16(s):
    x = (s * 4 + 2) & 0xFFFFFFFF
    s = ((x * (x + 1)) & 0xFFFFFFFF) >> 2
    return s, s & 0xFFFF


def _seed(rng, spec):
    """a seed of rand16 whose first result has these low bits ('lo3': rand16 & 7 is 0 or not), or is above 57343 (rand_f
    above 0.75: 'rf' 1) or below it"""
    kind, want = spec
    while True:
        seed = rng.getrandbits(32)
        r = _rand16(seed)[1]
        if kind == 'lo3' and ((r & 7) == 0) == (want == 0):
            return seed
        if kind == 'rf0' and r == 0:            # rand_f is exactly -1: the table's last entry is not below it
            return seed
        if kind == 'rf' and (r > 57600) == (want == 1) and (want == 1 or r < 56000):
            return seed


def side_show_update(t):
    t.ret = None
    i = _index(t, 'side_show_update')
    o = CASES[i % len(CASES)]
    rng = t.rng
    t.poke32(RAND_SEED, _seed(rng, o['seed']) if o.get('seed') else rng.getrandbits(32))
    t.poke8(SETTING, o.get('setting', i % 3))
    t.pokef(FRAME, 0.1 + 0.01 * (i % 7))
    c = _Calls(t)
    r = c.replace
    r(A['zap_make'], '-', tag=1, mem=((0, 3, 0, 4), (0, 8, 0x18, 4), (0, 5, 0x39, 1, 'b')))
    r(A['zap_pair_make'], 'f-ccc', tag=2, mem=((0, 2, 4, 4),))
    r(A['fall_make'], '-', tag=3, mem=((0, 6, 0, 4),) if o.get('nokind') else ((0, 6, 0, 4), (0, 1, 0x38, 1, 'b')))
    r(A['falling_b_make'], '-', tag=4, mem=((0, 8, 0, 4), (0, 2, 0x38, 1, 'b')))
    r(A['drop_make'], '-ffh', tag=5, mem=((0, 9, 0, 4), (0, 1, 0x38, 1, 'b')))
    r(A['zap_sway_make'], '-', tag=6, mem=((0, 8, 0, 4), (0, 3, 0x38, 1, 'b')))
    r(A['task_end'], 'p', tag=7)
    b = bytearray(0x18 + 0x2C)
    for k in range(0, len(b), 4):
        struct.pack_into('<f', b, k, rng.uniform(-30.0, 30.0))
    b[:0x18] = bytes(0x18)
    u = lambda off, fmt, *v: struct.pack_into(fmt, b, 0x18 + off, *v)
    u(0x00, '<B', o['state'])
    u(0x04, '<f', o.get('pos', rng.uniform(-20, 20)))
    u(0x08, '<f', o.get('span', rng.uniform(-10, 130)))
    u(0x14, '<B', o.get('dir', rng.randint(0, 1)))
    u(0x16, '<B', o.get('turn', rng.randint(0, 3)))
    u(0x17, '<B', o.get('phase', rng.randint(0, 3)))
    u(0x18, '<B', o.get('flip', rng.randint(0, 1)))
    u(0x19, '<B', o.get('timer', 1))
    u(0x1A, '<H', o.get('count', rng.randint(0, 20)))
    u(0x1C, '<B', o.get('n', rng.randint(0, 24)))
    u(0x20, '<f', rng.uniform(0, 10))
    u(0x28, '<H', o['t'])
    return [t.bytes(bytes(b)) + 0x18]


side_show_update.calls = len(CASES)
