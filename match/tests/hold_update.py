"""tests for match/src/hold_update.c (tools/difftest.py; match/GUIDE.md says how they are written). The holding thing's work
(HoldWork, 0x290 bytes, its header before it) is built per call from CASES (a state and what its sides, frame, progress,
burst flags and what the parts' step says are set to), the rest junk; the two ships are 0x134-byte blobs in the ships table,
the camera's work a small buffer with its on byte. What the update calls (the parts' set-up, follow, step, stow, wave step and
release, the camera tweens, the charges, the input clears, the matrix calls, task_end) is a recorder (_Calls) noting its
arguments and giving back what the case chooses."""
import random
import struct

from model import _Calls

STAGE = 0x8C1E7D24
SHIPS, CAM, PLAY_PLAYERS = 0x8C1E7E88, 0x8C1E7E90, 0x8C174E50
A = dict(hold_part_setup=0x8C0CD7DC, hold_arrived=0x8C0CD628, hold_follow=0x8C0CDA34, hold_stow=0x8C0CDAB0,
         hold_wave_step=0x8C0CDC54, hold_release=0x8C0CDD90, charge_create=0x8C089AC4, player_clear_input=0x8C08705C,
         tween_int_start=0x8C07FF14, tween_float_start=0x8C080058, task_end=0x8C079474, njPushMatrixEx=0x8C05A460,
         njPopMatrixEx=0x8C05A2DC, njTranslateEx=0x8C05D1F4, njRotateX=0x8C05A9A0, njRotateY=0x8C05AA34,
         njRotateZ=0x8C05AAD0, njCalcPointEx=0x8C03C5E4)
UNREACHED = {'hold_update': 'the switch\'s test for a state below 0 (8C0CDE9E) never holds: the state is a byte the game zero-extends'}
SIGS = {}
NEG = -1
SIDES = ((0, 0), (1, 1), (NEG, NEG), (0, NEG), (NEG, 1), (1, 0), (NEG, 0), (1, NEG))


def _cases():
    c = []
    for fr in (22, 21, 23, 0, 0xFFFF, 100):
        c.append((0, dict(frame=fr, sides=(0, 1))))
    for sd in SIDES:
        for arr in (0, 1, 5):
            c.append((1, dict(sides=sd, arr=arr)))
    c.append((1, dict(sides=(2, 2), arr=1)))
    for sd in SIDES:
        for fr in (0, 50, 100, 101, 102, 0xFFFF):
            c.append((2, dict(sides=sd, frame=fr)))
    c.append((2, dict(sides=(2, 3), frame=3)))
    for sd in SIDES:
        for burst in ((0, 0), (1, 1), (1, 0), (0, 1), (5, 0)):
            for fr in (3, 140):
                c.append((3, dict(sides=sd, burst=burst, frame=fr, arr=fr == 140)))
    for fr in (0, 19, 20, 21, 139, 140, 141, 0xFFFF):
        for arr in (0, 1):
            c.append((3, dict(sides=(0, 1), burst=(1, 1), frame=fr, arr=arr)))
    c.append((3, dict(sides=(2, 3), burst=(1, 1), frame=30, arr=1)))
    for sd in SIDES:
        for prog in (0x3F00, 0x3F01, 0x3E00, 0x4000, 0, 0x7F00):
            c.append((4, dict(sides=sd, progress=prog, arr=prog & 1 or prog == 0x3F00)))
    c.append((4, dict(sides=(2, 3), progress=0x3F00, arr=1)))
    for sd in SIDES:
        for on in (1, 0, 2):
            c.append((5, dict(sides=sd, cam_on=on)))
    c += [(6, {}), (7, dict(sides=(0, 1))), (200, {}), (255, dict(sides=(NEG, 0)))]
    return c


CASES = _cases()


def _index(t, name):
    for s in range(len(CASES) + 64):
        if random.Random(s * 7919 + len(name)).getstate() == t.rng.getstate():
            return s
    return 0


def _fakes(t, c, arr):
    c.replace(A['hold_part_setup'], 'cp', tag=1)
    c.replace(A['hold_arrived'], 'p', ret=int(arr), tag=2)
    c.replace(A['hold_follow'], 'cp', tag=3)
    c.replace(A['hold_stow'], 'cp', tag=4)
    c.replace(A['hold_wave_step'], 'cp', tag=5)
    c.replace(A['hold_release'], 'cp', tag=6)
    c.replace(A['charge_create'], 'i', tag=7)
    c.replace(A['player_clear_input'], 'i', tag=8)
    c.replace(A['tween_int_start'], 'cppii', tag=9)
    c.replace(A['tween_float_start'], 'cppif', tag=10)
    c.replace(A['task_end'], 'p', tag=11)
    c.replace(A['njPushMatrixEx'], '', tag=12)
    c.replace(A['njPopMatrixEx'], '', tag=13)
    c.replace(A['njTranslateEx'], 'b12', tag=14)
    c.replace(A['njRotateX'], 'ii', tag=15)
    c.replace(A['njRotateY'], 'ii', tag=16)
    c.replace(A['njRotateZ'], 'ii', tag=17)
    c.replace(A['njCalcPointEx'], 'b12p', tag=18)


def hold_update(t):
    t.ret = None
    i = _index(t, 'hold_update')
    state, o = CASES[i % len(CASES)]
    rng = t.rng
    c = _Calls(t)
    _fakes(t, c, o.get('arr', rng.randint(0, 1)))
    ships = []
    for k in range(2):
        b = bytearray(rng.getrandbits(8) for _ in range(0x134))
        struct.pack_into('<3f', b, 0x60, *[rng.uniform(-30, 30) for _ in range(3)])
        struct.pack_into('<f', b, 0x3C, rng.uniform(-1, 1))
        ships.append(t.bytes(bytes(b)))
    t.poke32(SHIPS, ships[0])
    t.poke32(SHIPS + 4, ships[1])
    cam = bytearray(rng.getrandbits(8) for _ in range(0x20))
    cam[0] = o.get('cam_on', rng.randint(0, 2))
    t.poke32(CAM, t.bytes(bytes(cam)))
    t.poke8(PLAY_PLAYERS, rng.randint(1, 3))
    b = bytearray(rng.getrandbits(8) for _ in range(0x290))
    s = lambda off, fmt, *v: struct.pack_into(fmt, b, off, *v)
    s(0x00, '<B', state)
    sd = o.get('sides', (rng.choice((-1, 0, 1)), rng.choice((-1, 0, 1))))
    s(0x01, '<2b', *sd)
    s(0x06, '<H', o.get('frame', rng.randint(0, 200)))
    s(0x08, '<6f', *[rng.uniform(-30, 30) for _ in range(6)])
    s(0x20, '<6i', *[rng.randint(-0x8000, 0x8000) for _ in range(6)])
    s(0x68, '<6i', *[rng.randint(-0x8000, 0x8000) for _ in range(6)])
    s(0x80, '<6i', *[rng.randint(-0x8000, 0x8000) for _ in range(6)])
    s(0x98, '<i', o.get('progress', rng.randint(0, 0x8000)))
    burst = o.get('burst', (rng.randint(0, 1), rng.randint(0, 1)))
    s(0x150, '<2B', *burst)
    t.bytes(bytes(0x18))
    return [t.bytes(bytes(b))]


hold_update.calls = len(CASES)
