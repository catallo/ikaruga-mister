"""tests for match/src/fig8_burst.c (tools/difftest.py; match/GUIDE.md says how they are written). The controller's work
(0xC0 bytes of what the phase reads, then to 0x110) is built per call from CASES (a phase, the frame, the setting, the
stage's flag 4, the step, the place's side, the timer, the ring count and the side), the rest junk. The aim and the arm
bolt make are recorders (_Calls) noting their arguments (the bolts also the place's two floats); njSin and the random
numbers run as the game's own. One call per case."""
import random
import struct

from model import _Calls
from common import ARENA

AIM, ARM_MAKE = 0x8C0CA394, 0x8C0CC384
STAGE_FLAGS, SETTING, RAND_SEED = 0x8C1E7D50, 0x8C174E18, 0x8C174E90
SIGS = {}
UNREACHED = {'fig8_burst_step': 'the switch\'s test for a phase below 0 (8C0CA990, 8C0CA992) never holds: the phase is a byte the game zero-extends'}


def _cases():
    c = []
    # phase 0 (goes on into 1: frame under or at 60), the flag has no effect on it
    for fr in (0, 59, 60, 61, 0xFFFF):
        for st in (0, 1, 2, 3):
            c.append(dict(phase=0, frame=fr, setting=st))
    for fr in (0, 59, 60, 61, 500):
        for st in (0, 1, 2, 3):
            c.append(dict(phase=1, frame=fr, setting=st))
    c.append(dict(phase=1, frame=60, setting=0, flag=4))
    # the flag 4's cut of the step in phases 1 to 4: below, at and above its floor
    for ph in (1, 2, 3, 4, 5, 9):
        for step in (0x80, 0x180, 0x181, 0x200, 0x300, 0x1FF, 0x100, 0x17F):
            c.append(dict(phase=ph, step=step, flag=4, frame=30, timer=1))
    for ph in (0, 1, 2, 3, 4, 5):
        c.append(dict(phase=ph, flag=0, step=0x80, frame=10, timer=1))
    # phase 2: the place at either side of zero (and zero)
    for x in (-10.0, 10.0, 0.0, 0.5, -0.5):
        for step in (0x1F0, 0x200, 0x100, 0x1EF, 0x1F1):
            c.append(dict(phase=2, x=x, step=step, flag=0))
        c.append(dict(phase=2, x=x, step=0x1F0))
    # phase 3: the sine path, the turn's end (at, above and below 16384)
    for ang in (0.0, 100.0, 8000.0, 16000.0, 16383.0, 16384.0, 16500.0):
        for step in (0x80, 0x200):
            c.append(dict(phase=3, angle=ang, step=step))
    # phase 4: the rings (timer multiples of 32, or not), the ring count's parity, the side
    for timer in (0, 32, 64, 1, 31, 33, 0xFFE0, 5):
        for rounds in (0, 1, 2, 3):
            for side in (0, 1):
                c.append(dict(phase=4, timer=timer, rounds=rounds, side=side))
    c.append(dict(phase=4, timer=0, rounds=0xFFFF, side=1))
    c.append(dict(phase=4, timer=0, rounds=0xFFFE, side=0))
    return c


CASES = _cases()


def _index(t, name):
    for s in range(len(CASES) + 64):
        if random.Random(s * 7919 + len(name)).getstate() == t.rng.getstate():
            return s
    return 0


def fig8_burst_step(t):
    t.ret = None
    i = _index(t, 'fig8_burst_step')
    o = CASES[i % len(CASES)]
    r = t.rng
    t.poke32(RAND_SEED, r.getrandbits(32))
    t.poke8(SETTING, o.get('setting', r.randint(0, 2)))
    t.poke8(STAGE_FLAGS, o.get('flag', r.choice((0, 2, 4, 6))) | (r.choice((0, 8)) if o.get('flag') is None else 0))
    c = _Calls(t)
    big = t.buf(0x1000)
    struct.pack_into('<I', t.mem, c.cell - ARENA, big)          # a log long enough for 68 bolts
    c.replace(AIM, 'p', ret=r.choice((0, 0x1234, 0xFFFF9000, 0x7FFF, 0x10001)), tag=1, mem=[(0, 2, 0, 4)])
    c.replace(ARM_MAKE, 'fipii', tag=2, mem=[(1, 2, 0, 4)])
    w = bytearray(r.getrandbits(8) for _ in range(0x110))

    def s(off, fmt, *v):
        struct.pack_into(fmt, w, off, *v)
    s(0xA0, '<B', o['phase'])
    s(0x64, '<H', o.get('frame', r.randrange(0x10000)))
    s(0x68, '<3f', o.get('x', r.uniform(-30, 30)), r.uniform(-30, 30), r.uniform(-5, 5))
    s(0x80, '<f', o.get('angle', r.uniform(0, 16000)))
    s(0xA1, '<B', o.get('side', r.randrange(256)))
    s(0xA2, '<H', o.get('timer', r.randrange(0x10000)))
    s(0xA4, '<H', o.get('rounds', r.randrange(0x10000)))
    s(0xA8, '<i', o.get('step', r.choice((0x80, 0x100, 0x180, 0x200, 0x300, r.randrange(0, 0x400)))))
    s(0xF4, '<3f', r.uniform(-30, 30), r.uniform(-30, 30), r.uniform(-5, 5))
    s(0x100, '<2f', r.uniform(-15, 15), r.uniform(0, 30))
    return [t.bytes(bytes(w))]


fig8_burst_step.calls = len(CASES)
