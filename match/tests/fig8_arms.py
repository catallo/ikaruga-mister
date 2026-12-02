"""tests for match/src/fig8_arms.c (tools/difftest.py; match/GUIDE.md says how they are written). The controller's work
(Fig8Ctl): its phase, angle, timer and count are set per call so that each phase, each difficulty, the sine and the end of
the turn, the bursts (on and off their 64 frames) and the stage's count cut are reached. aim_at_players is a recorder (its
place noted, the angle it gives chosen per call, positive or negative); FUN_8c0cc384 (an arm bolt made) is a recorder;
njSin and rand16 run as the game's."""
import struct

from model import _Calls

AIM, ARM_MAKE = 0x8C0CA394, 0x8C0CC384
STAGE_FLAGS, DIFFICULTY = 0x8C1E7D50, 0x8C174E18
SIGS = {}

# (phase, the ring's turn ends this step, the difficulty) for each of the 25 calls: every phase, the end of the turn
# at each setting (3 too: no count set), the sine path, and bursts on and off their frames
PLAN = [(0, 0, 0), (1, 1, 1), (1, 1, 2), (2, 0, 0), (2, 0, 1), (1, 0, 0), (3, 0, 0), (2, 0, 2), (1, 1, 3), (2, 0, 0),
        (2, 0, 1), (0, 0, 2), (1, 1, 0), (1, 0, 1), (2, 0, 0), (2, 0, 2), (2, 0, 1), (1, 1, 1), (3, 0, 0), (2, 0, 2),
        (1, 0, 0), (1, 1, 2), (2, 0, 1), (2, 0, 0), (2, 0, 2)]

_K = [0]


def _next():
    """which of the 25 calls this is (0 to 24, in order)"""
    _K[0] += 1
    return (_K[0] - 1) % 25


def fig8_arms_step(t):
    """the arms phase's step: phase 0 starts the ring and turns it in the same step; phase 1 turns it (the sine path, or
    at its end with the difficulty's count); phase 2 bursts on the frames that are multiples of 64, the count cut by the
    stage's flag 4 (to at least 10); later phases only count the frame"""
    t.ret = None
    k = _next()
    r = t.rng
    phase, done, diff = PLAN[k]
    c = _Calls(t)
    c.replace(AIM, 'p', ret=(0x1234, 0xFFFF9000, 0x40, 0)[k % 4], tag=1, mem=[(0, 2, 0, 4)])
    c.replace(ARM_MAKE, 'fipii', tag=2)
    w = bytearray(r.getrandbits(8) for _ in range(0x110))
    struct.pack_into('<B', w, 0xAC, phase)
    struct.pack_into('<3f', w, 0x68, r.uniform(-30, 30), r.uniform(-30, 30), r.uniform(-5, 5))
    struct.pack_into('<f', w, 0x80, r.uniform(16256, 16380) if done else r.uniform(0, 16200))
    struct.pack_into('<H', w, 0xB0, (64 * (k % 3) + (0 if k % 2 else 5)) & 0xFFFF)
    struct.pack_into('<i', w, 0xB4, r.randrange(10, 31))
    struct.pack_into('<3f', w, 0xF4, r.uniform(-30, 30), r.uniform(-30, 30), r.uniform(-5, 5))
    struct.pack_into('<2f', w, 0x100, r.uniform(-5, 5), r.uniform(-5, 5))
    struct.pack_into('<H', w, 0x64, r.randrange(0x10000))
    struct.pack_into('<H', w, 0xAE, r.randrange(4))
    t.poke8(STAGE_FLAGS, (4 if k % 2 else 0) | r.choice((0, 2, 8)))
    t.poke8(DIFFICULTY, diff)
    return [t.bytes(bytes(w))]
