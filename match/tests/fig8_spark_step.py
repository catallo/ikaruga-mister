"""tests for match/src/fig8_spark_step.c (tools/difftest.py; match/GUIDE.md says how they are written). A spark's work
(0xA4 bytes after its 0x18-byte header) is built per call from CASES (its state, side bit, timer, glow, scale, turn step,
speed accumulator, kind, place, the owner's byte and the hit flag), the rest junk; its owner is a 0x200-byte buffer and
the two ships are buffers with their places. The burst and the grow bolt's make are recorders (_Calls) noting their
arguments (and the place and move they point at); polar_point gives a made-up move (its length and angle noted), and aim_turn, angle_diff, atan2f, njSin, task_end and the
random numbers run as the game's own. One call per case."""
import random
import struct

from model import _Calls

SHIPS, SEED = 0x8C1E7E88, 0x8C174E90
KILL_BURST, GROW_BOLT_MAKE, POLAR_POINT = 0x8C090394, 0x8C0CA104, 0x8C0796E0
SIGS = {}


def _cases():
    c = []
    # the view's edge: each side of it, in and out, before and after the 0x200 frames, with and without the side bit
    for pos in ((-33.0, 0.0), (33.0, 0.0), (0.0, -43.0), (0.0, 43.0), (-32.0, 42.0), (32.0, -42.0), (0.0, 0.0)):
        for side in (0, 1):
            for timer in (0, 0x1FF, 0x200, 0x1000):
                c.append(dict(state=2, pos=pos, side=side, timer=timer))
    # exactly at the edge: not ended
    for pos in ((-32.5, 0.0), (32.5, 0.0), (0.0, -42.5), (0.0, 42.5)):
        c.append(dict(state=2, pos=pos, side=0, timer=0x200))
    # its owner's byte and its hit flag
    for ob in (0, 1, 0x80):
        for hit in (0, 0x80, 0x7F, 0xFF):
            c.append(dict(state=0, owner_byte=ob, hit=hit, timer=5))
    # state 0: flying with its owner
    for side in (0, 1):
        for timer in (0, 59, 60, 61, 0x1FF, 0x300):
            c.append(dict(state=0, side=side, timer=timer, glow=0))
            c.append(dict(state=0, side=side, timer=timer, glow=1))
    # state 1: homing
    for side in (0, 1):
        for timer in (0, 7, 0x1FE, 0x1FF, 0x200, 600):
            for scale in (0.3, 1.0, 1.4):
                for turn in (-5, 0, 5, 0x3FF, 0x400, 0x500):
                    c.append(dict(state=1, side=side, timer=timer, scale=scale, turn=turn))
    # the speed's sum: a bolt dropped (past 4) or not, by kind
    for acc in (0.0, 1.0, 3.9, 4.0, 5.5):
        for kind in (0, 1, 0x22):
            c.append(dict(state=1, acc=acc, kind=kind, side=0, timer=40, turn=100, glow=1))
    c.append(dict(state=1, side=0, timer=0x300, turn=1, glow=0))
    c.append(dict(state=1, side=0, timer=0x1FF, turn=1, glow=0))
    # the speed's sum exactly 4: both speeds 1 (the sine does not matter), the sum 3 before
    c.append(dict(state=1, side=0, timer=40, turn=100, acc=3.0, speeds=(1.0, 1.0), kind=0))
    c.append(dict(state=1, side=1, timer=40, turn=100, acc=3.0, speeds=(1.0, 1.0), kind=1))
    # state 2 (neither 0 nor 1)
    for st in (2, 3, 0xFF):
        c.append(dict(state=st, glow=1, timer=2))
        c.append(dict(state=st, glow=0, timer=3))
    # the glow's sprite: timers odd and even
    for timer in (0, 1, 2, 3, 4, 5, 6, 7, 0x1FD, 0xFFFE):
        for glow in (0, 1):
            c.append(dict(state=1, timer=timer, glow=glow, side=1, turn=0x80))
    return c


CASES = _cases()


def _index(t, name):
    for s in range(len(CASES) + 64):
        if random.Random(s * 7919 + len(name)).getstate() == t.rng.getstate():
            return s
    return 0


def fig8_spark_update(t):
    t.ret = None
    i = _index(t, 'fig8_spark_update')
    o = CASES[i % len(CASES)]
    r = t.rng
    t.poke32(SEED, r.getrandbits(32))
    for k in range(2):
        b = bytearray(r.getrandbits(8) for _ in range(0x100))
        struct.pack_into('<3f', b, 0x60, r.uniform(-30, 30), r.uniform(-40, 40), r.uniform(-5, 5))
        t.poke32(SHIPS + 4 * k, t.bytes(bytes(b)))
    owner = bytearray(r.getrandbits(8) for _ in range(0x200))
    owner[0x13A] = o.get('owner_byte', 0)
    struct.pack_into('<2f', owner, 0x2C, r.uniform(-1, 1), r.uniform(-1, 1))
    c = _Calls(t)
    c.replace(KILL_BURST, 'fippi', tag=1, mem=((1, 3, 0, 4), (2, 3, 0, 4)))
    c.replace(GROW_BOLT_MAKE, 'iphi', tag=2, mem=((1, 2, 0, 4),))
    pts = [struct.unpack('<I', struct.pack('<f', r.uniform(-1.5, 1.5)))[0] for _ in range(3)]
    c.replace(POLAR_POINT, 'fi-', tag=3, put=((1, pts),))
    w = bytearray(r.getrandbits(8) for _ in range(0xA4))

    def s(off, fmt, *v):
        struct.pack_into(fmt, w, off, *v)
    pos = o.get('pos', (r.uniform(-30, 30), r.uniform(-40, 40)))
    s(0x01, '<B', o['state'])
    s(0x02, '<B', r.randrange(2))
    s(0x03, '<B', o.get('kind', r.randrange(2)))
    s(0x04, '<B', o.get('glow', r.randrange(2)))
    s(0x05, '<B', o.get('side', r.randrange(2)))
    s(0x06, '<H', o.get('timer', r.randrange(0x400)))
    s(0x08, '<I', t.bytes(bytes(owner)))
    lo = r.uniform(0.1, 0.5)
    s(0x0C, '<2f', *o.get('speeds', (lo, lo + r.uniform(0.1, 1.0))))
    s(0x14, '<3f', pos[0], pos[1], r.uniform(-1, 1))
    s(0x20, '<i', r.randrange(-0x8000, 0x8000))
    s(0x24, '<i', r.randrange(0, 0x10000) if r.randrange(2) else r.randrange(-0x8000, 0x8000))
    s(0x38, '<i', o.get('turn', r.randrange(-50, 0x500)))
    s(0x3C, '<i', r.randrange(0x10000))
    s(0x40, '<3f', r.uniform(-30, 30), r.uniform(-40, 40), r.uniform(-5, 5))
    s(0x4C, '<f', o.get('acc', r.uniform(0, 5)))
    s(0x60, '<f', o.get('scale', r.uniform(0, 1.5)))
    s(0x67, '<B', o.get('hit', r.choice((0, 0, 0x7F))))
    return [t.bytes(bytes(0x18) + bytes(w)) + 0x18]


fig8_spark_update.calls = len(CASES)
