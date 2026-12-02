"""tests for match/src/six_part_update.c (tools/difftest.py; match/GUIDE.md says how they are written). The model's work (0x34
bytes, its task header before it) is built per call from CASES (a state and what its counters, turns, flags and the
stage's section, wait and position are set to), the rest junk. What the update calls (the midi sound, the camera float's
tween, task_end) is a recorder (_Calls) noting its arguments."""
import random
import struct

from model import _Calls

STAGE = 0x8C1E7D24
STAGE_POS = STAGE + 0x40
FRAME_RUN = 0x8C174E04
A = dict(snd_midi_play=0x8C07DD44, tween_float_start=0x8C080058, task_end=0x8C079474)
SIGS = {}
UNREACHED = {'six_part_update': 'the switch\'s test for a state below 0 (8C0CCBB8) never holds: the state is a byte the game zero-extends'}


def _cases():
    c = []
    for pos in (0.0, 15999.0, 16000.0, 16000.5, 20000.0, -5.0):
        c.append((0, dict(pos=pos)))
    for rs, ang in ((0, 0), (5, 0x100), (31, 0xFE0), (32, 0xFFF), (33, 0x1000), (40, 0x1001), (0x20, 0x1000), (10, 0x2000),
                    (31, 0x1000), (0x1F, 0xFFF)):
        c.append((1, dict(rs=rs, ang=ang)))
    for sec, wt in ((1, 1), (0, 1), (1, 0), (2, 1), (1, 2), (0, 0), (1, 1)):
        c.append((2, dict(sec=sec, wt=wt)))
    # state 3: the frame counter (multiples of 16 and 32), the spins at their bounds, the flags
    for fr in (0, 16, 32, 8, 1, 48, 64, 31, 15):
        for sp, ty, tz in ((0, 0, 0), (64, 0, 0), (63, 1, 1), (-64, 1, 1), (-63, 1, 0), (63, 0, 1), (64, 1, 1), (-65, 0, 1),
                           (48, 0, 0), (47, 1, 1), (-48, 1, 1), (-47, 0, 0)):
            c.append((3, dict(fr=fr, spin=(sp, sp if fr % 2 == 0 else -sp, sp), ty=ty, tz=tz, wt=0)))
    for fr in (0, 16, 5):
        for spin in ((64, 64, 48), (64, 64, 47), (63, 64, 48), (65, -64, -48), (64, -64, -49), (0, 0, 0)):
            for ty, tz in ((0, 0), (1, 1), (0, 1), (1, 0)):
                c.append((3, dict(fr=fr, spin=spin, ty=ty, tz=tz, wt=0)))
    for wt in (2, 1, 0, 3, 2):
        c.append((3, dict(wt=wt, fr=7)))
    c.append((3, dict(wt=2, rot=(0x12345, -0x9000, 0x7FFFFFF0), fr=3)))
    c.append((3, dict(wt=2, rot=(-0x20000, 0xFFFF, 0x8000), fr=3, spin=(0, 0, 0))))
    # states 4 to 7
    for st in (4, 5, 6, 7):
        for rot in ((100, -100, 3), (0, 1000000, -1000000), (0x7FFFFFFF, -0x7FFFFFFF, 99), (-7, 7, 0)):
            c.append((st, dict(rot=rot)))
    for sec in (0, 1, 2, 3):
        c.append((4, dict(sec=sec)))
    for pos in (24.0, 25.0, 25.5, 26.0, 10000.0, -3.0):
        c.append((5, dict(pos=pos)))
    for fall, sx in ((0.0, 5.0), (-0.1, 0.01), (-0.35, 0.1), (-0.34, 0.5), (-0.349, 0.2), (-0.4, 30.0), (0.1, 0.0), (-0.01, 0.0),
                     (-0.2, 0.2), (-0.34, 0.0), (0.0, 0.0), (-0.1, 0.1)):
        c.append((6, dict(fall=fall, sx=sx)))
    for pos in (749.0, 750.0, 750.5, 800.0, 0.0):
        c.append((7, dict(pos=pos)))
    c += [(8, {}), (9, {}), (200, {}), (255, {})]
    return c


CASES = _cases()


def _index(t, name):
    for s in range(len(CASES) + 64):
        if random.Random(s * 7919 + len(name)).getstate() == t.rng.getstate():
            return s
    return 0


def six_part_update(t):
    t.ret = None
    i = _index(t, 'six_part_update')
    state, o = CASES[i % len(CASES)]
    rng = t.rng
    c = _Calls(t)
    c.replace(A['snd_midi_play'], 'ph', tag=1)
    c.replace(A['tween_float_start'], 'cppif', tag=2)
    c.replace(A['task_end'], 'p', tag=3)
    b = bytearray(rng.getrandbits(8) for _ in range(0x34))
    b[0] = state
    s = lambda off, fmt, *v: struct.pack_into(fmt, b, off, *v)
    s(0x04, '<i', rng.randint(-5, 5))
    s(0x09, '<B', o.get('ty', rng.randint(0, 1)))
    s(0x0A, '<B', o.get('tz', rng.randint(0, 1)))
    s(0x0C, '<3i', *o.get('rot', [rng.randint(-0x20000, 0x20000) for _ in range(3)]))
    s(0x18, '<3i', *o.get('spin', [rng.randint(-70, 70) for _ in range(3)]))
    s(0x24, '<i', o.get('rs', rng.randint(0, 40)))
    s(0x28, '<i', o.get('ang', rng.randint(0, 0x1200)))
    s(0x2C, '<f', o.get('fall', rng.uniform(-0.5, 0.2)))
    s(0x30, '<f', o.get('sx', rng.uniform(-3, 60)))
    t.pokef(STAGE_POS, o.get('pos', rng.choice((0.0, 20.0, 30.0, 700.0, 800.0, 16001.0, 15000.0))))
    t.poke8(STAGE + 0x15, o.get('sec', rng.randint(0, 2)))
    t.poke8(STAGE + 0x16, o.get('wt', rng.randint(0, 2)))
    t.poke32(FRAME_RUN, o.get('fr', rng.randint(0, 100)))
    return [t.bytes(bytes(0x18) + bytes(b)) + 0x18]


six_part_update.calls = len(CASES)
