"""tests for match/src/boss_piece.c (tools/difftest.py; match/GUIDE.md says how they are written). A piece's work (0x74 bytes)
is built here with its place, depth, velocity, radius, hit object (team at +0x22, flag +0x23, hit points at +0x28), frame, counter,
angle, sprite and scale pointer. The big boss's centre (8C200DFC) and the stage flag 0x2C (8C1E7D50) are poked; the camera's
distance is poked for the draw. The draw is shallow. The update's task end, puff, debris and area probe are recorders (the probe
answers 0 or 1 by the call); the make's task, its matrix calls and its polar point are recorders too, the polar point giving the
velocity (three random floats, the same in both runs)."""
import struct

from model import _Calls
from main import _addr

TASK_CREATE = 0x8C079314
TASK_END = 0x8C079474
ABSORB_PUFF_ONE = 0x8C090D34
DEBRIS_BURST = 0x8C09093C
AREA_PROBE = 0x8C08B1E4
CENTRE = 0x8C200DFC
CAM = 0x8C1E7E90
STAGE_FLAG_2C = 0x8C1E7D50
SIGS = {'njPushMatrixEx': '', 'njPopMatrixEx': '', 'njTranslate': 'ifff', 'sprite_draw_here_z': 'fiipi',
        'hit_list_add': 'ip', 'task_create': 'ppii>p', 'task_end': 'p', 'absorb_puff_one': 'p',
        'debris_burst': 'p', 'area_probe': 'p>i', 'polar_point': 'fip'}
_CALLS = [0]


def _bits(v):
    """a float's bits, as a word"""
    return struct.unpack('<I', struct.pack('<f', v))[0]


def _next():
    """which of the 25 calls this is (0 to 24, in order)"""
    _CALLS[0] += 1
    return (_CALLS[0] - 1) % 25


def _centre(t):
    """the big boss's centre poked; returns it"""
    x, y = t.rng.uniform(-30, 30), t.rng.uniform(-30, 30)
    t.pokef(CENTRE, x)
    t.pokef(CENTRE + 4, y)
    return x, y


def _piece(t, pos, depth, team, flag, hp, frame, counter, scale, radius=2.5):
    """a piece's work (0x74 bytes): place (z junk), depth, velocity junk, radius, its hit object (team, flag, hp), frame,
    counter, angle, sprite base 0x10404, scale pointer (8C0F6BF4 or 0)"""
    w = bytearray(t.rng.getrandbits(8) for _ in range(0x74))
    struct.pack_into('<2f', w, 0, *pos)
    struct.pack_into('<f', w, 0xC, depth)
    struct.pack_into('<3f', w, 0x10, t.rng.uniform(-3, 3), t.rng.uniform(-3, 3), 0.0)
    struct.pack_into('<f', w, 0x1C, radius)
    w[0x22] = team
    w[0x23] = flag
    struct.pack_into('<H', w, 0x28, hp)
    w[0x60] = frame
    w[0x61] = counter
    struct.pack_into('<i', w, 0x64, t.rng.randint(0, 0xFFFF))
    struct.pack_into('<I', w, 0x68, 0x10404)
    struct.pack_into('<I', w, 0x70, scale)
    return t.bytes(bytes(w))


def _far(t, cx, cy):
    """a place inside the playfield (x within 30, y within 40) at least 28 from the centre, by rejection"""
    for _ in range(1000):
        x, y = t.rng.uniform(-30, 30), t.rng.uniform(-40, 40)
        if (x - cx) ** 2 + (y - cy) ** 2 >= 800.0:
            return x, y
    return -30.0, 40.0


def _cam(t):
    """the stage camera's work with its distance at +8 (poked into 8C1E7E90)"""
    c = t.bytes(bytes(t.rng.getrandbits(8) for _ in range(0x20)))
    t.poke32(CAM, c)
    t.poke32(c + 8, t.rng.randint(-600, 600) & 0xFFFFFFFF)


# -- boss_piece_draw --------------------------------------------------------------------------------------------
def boss_piece_draw(t):
    t.ret = None
    t.shallow = True
    k = _next()
    _cam(t)
    pos = (t.rng.uniform(-40, 40), t.rng.uniform(-40, 40))
    p = _piece(t, pos, t.rng.uniform(0.5, 1.5), (0x11, 0x22)[k % 2], 0, 1, t.u32(0, 3), 0,
               0x8C0F6BF4 if k % 3 != 2 else 0)
    return [p]


# -- boss_piece_update ------------------------------------------------------------------------------------------
def boss_piece_update(t):
    """k: past the playfield (x beyond 30 or y beyond 40, by its radius) on k % 8 == 7; its hit points gone on k % 7 == 6;
    far from the centre (the probe runs) on k % 3 != 0, the probe answering 1 on k % 2 == 1; the stage flag 0x2C bit 1 on
    k % 9 == 8; its object hit on k % 5 == 4; just inside the edges (x 29, y 38) on k % 8 == 5, exactly 2.5 past x on k % 8 == 3;
    else it moves, its frame on every other call"""
    t.ret = None
    k = _next()
    c = _Calls(t)
    c.replace(TASK_END, 'p')
    c.replace(ABSORB_PUFF_ONE, 'p')
    c.replace(DEBRIS_BURST, 'p')
    c.replace(AREA_PROBE, 'p>i', ret=k % 2)
    t.poke8(STAGE_FLAG_2C, 2 if k % 9 == 8 else 0)
    cx, cy = _centre(t)
    if k % 8 == 7:
        pos = (t.rng.choice((-1, 1)) * t.rng.uniform(31, 60), t.rng.uniform(-30, 30))
    elif k % 8 == 5:
        pos = (-29.0, 38.0) if k % 16 == 5 else (29.0, -38.0)
    elif k % 8 == 3:
        pos = (-32.5 if k % 16 == 3 else 32.5, 0.0)
    elif k % 3 != 0:
        pos = _far(t, cx, cy)
    else:
        pos = (cx + t.rng.uniform(-10, 10), cy + t.rng.uniform(-10, 10))
    p = _piece(t, pos, t.rng.uniform(0.5, 1.5), 0x11, 1 if k % 5 == 4 else 0,
               0 if k % 7 == 6 else t.rng.randint(1, 3), t.u32(0, 3), t.u32(0, 255), 0x8C0F6BF4,
               2.5 if k % 4 else 0.0)
    return [p]


# -- boss_piece_make --------------------------------------------------------------------------------------------
def boss_piece_make(t):
    """k: the point's z zero on k % 2 (its depth 1.0005); the task made or not (k % 5 == 4: not)"""
    t.ret = None
    k = _next()
    c = _Calls(t)
    arm = t.buf(0x18 + 0x74)
    c.replace(TASK_CREATE, 'ppii>p', ret=0 if k % 5 == 4 else arm + 0x18)
    c.replace(_addr('njPushMatrixEx'), '', tag=1)
    c.replace(_addr('njUnitMatrix'), 'p', tag=2)
    c.replace(_addr('njPopMatrixEx'), '', tag=3)
    c.replace(_addr('polar_point'), 'fip', tag=4, put=((1, [_bits(t.rng.uniform(-3, 3)) for _ in range(3)]),))
    z = 0.0 if k % 2 else t.rng.uniform(0.5, 2.0)
    pt = t.bytes(struct.pack('<3f', t.rng.uniform(-40, 40), t.rng.uniform(-40, 40), z))
    return [(0x11, 0x22)[k % 2], pt, t.u32(0, 0xFFFF), t.f(0.0, 6.0)]
