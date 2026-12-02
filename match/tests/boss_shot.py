"""tests for match/src/boss_shot.c (tools/difftest.py; match/GUIDE.md says how they are written). A shot's work (0x8C bytes, its
task header before it where the update needs its owner's: the ring's dying byte at -0x17) is built here with its place, its
hit object (team, flag, hit points), its timer, frame, owner, place and heading pointers. The big boss's centre (8C200DFC) and
the camera's distance (its work's +8, through 8C1E7E90) are poked. The draw is shallow: its matrix calls, its sprite and its hit
list are noted. The update's task end, puff, debris and hit effect are recorders; the place and the probe run as the game's."""
import math
import struct

from model import _Calls
from main import _addr

TASK_CREATE = 0x8C079314
TASK_END = 0x8C079474
ABSORB_PUFF_ONE = 0x8C090D34
DEBRIS_BURST = 0x8C09093C
SHOT_HIT_CREATE = 0x8C08C5D0
CENTRE = 0x8C200DFC
CAM = 0x8C1E7E90
STAGE_FLAG_2C = 0x8C1E7D50
SIGS = {'njPushMatrixEx': '', 'njPopMatrixEx': '', 'njTranslate': 'ifff', 'sprite_draw_here_z': 'fiipi',
        'hit_list_add': 'ip', 'task_create': 'ppii>p', 'task_end': 'p', 'absorb_puff_one': 'p',
        'debris_burst': 'p', 'shot_hit_create': 'ippff'}
_CALLS = [0]


def _bits(v):
    """a float's bits, as a word"""
    return struct.unpack('<I', struct.pack('<f', v))[0]


def _place_calls(t, c):
    """the matrix calls of boss_shot_place as recorders: njCalcPointEx gives the shot's new place (three random floats)"""
    c.replace(_addr('njPushMatrixEx'), '', tag=1)
    c.replace(_addr('njTranslateEx'), 'p', tag=2)
    c.replace(_addr('njRotateZ'), 'pi', tag=3)
    c.replace(_addr('njCalcPointEx'), 'b12p', tag=4,
              put=((1, [_bits(t.rng.uniform(-60, 60)) for _ in range(3)]),))
    c.replace(_addr('njPopMatrixEx'), '', tag=5)


def _next():
    """which of the 25 calls this is (0 to 24, in order)"""
    _CALLS[0] += 1
    return (_CALLS[0] - 1) % 25


def _centre(t, near=None):
    """the big boss's centre poked; returns it"""
    x, y = t.rng.uniform(-30, 30), t.rng.uniform(-30, 30)
    t.pokef(CENTRE, x)
    t.pokef(CENTRE + 4, y)
    return x, y


def _owner(t, dying):
    """a ring's work (0x5C bytes) with its task header before it (dying at +1); returns the work's address"""
    hdr = bytearray(0x18)
    hdr[1] = dying
    w = bytearray(t.rng.getrandbits(8) for _ in range(0x5C))
    a = t.bytes(bytes(hdr) + bytes(w))
    return a + 0x18


def _shot(t, pos, hp, team, flag, timer, frame, owner, speed, accel=0.25):
    """a shot's work (0x8C bytes): place, depth, velocity junk; its hit object at +0x20 (team at +0x22, flag +0x23, hp
    at +0x28); timer +0x60, sprite +0x64, frame +0x68, owner +0x6C, place pointer +0x70, heading pointer +0x74, scale
    junk, accel +0x80, speed +0x84"""
    w = bytearray(t.rng.getrandbits(8) for _ in range(0x8C))
    struct.pack_into('<3f', w, 0, *pos)
    struct.pack_into('<f', w, 0xC, 1.0004)
    w[0x22] = team
    w[0x23] = flag
    struct.pack_into('<H', w, 0x28, hp)
    struct.pack_into('<H', w, 0x60, timer)
    w[0x68] = frame
    struct.pack_into('<I', w, 0x6C, owner)
    struct.pack_into('<I', w, 0x70, t.bytes(struct.pack('<3f', *(t.rng.uniform(-40, 40) for _ in range(3)))))
    struct.pack_into('<I', w, 0x74, t.bytes(struct.pack('<i', t.rng.randint(0, 0xFFFF))))
    struct.pack_into('<f', w, 0x80, accel)
    struct.pack_into('<f', w, 0x84, speed)
    return t.bytes(bytes(w))


def _cam(t):
    """the stage camera's work with its distance at +8 (poked into 8C1E7E90)"""
    c = t.bytes(bytes(t.rng.getrandbits(8) for _ in range(0x20)))
    t.poke32(CAM, c)
    t.poke32(c + 8, t.rng.randint(-600, 600) & 0xFFFFFFFF)


# -- big_boss_near ----------------------------------------------------------------------------------------------
def big_boss_near(t):
    """k % 7 == 6: exactly 26 from the centre (whole numbers, so the squared distance is exactly 676): not near"""
    t.ret = 'r0'
    k = _next()
    if k % 7 == 6:
        cx, cy = float(t.rng.randint(-30, 30)), float(t.rng.randint(-30, 30))
        t.pokef(CENTRE, cx)
        t.pokef(CENTRE + 4, cy)
        return [t.bytes(struct.pack('<2f', cx + 26.0, cy))]
    cx, cy = _centre(t)
    r = (10.0, 25.0, 26.0, 27.0, 60.0)[k % 5] * t.rng.uniform(0.9, 1.1)
    a = t.rng.uniform(0, 6.28)
    x, y = cx + r * math.cos(a), cy + r * math.sin(a)
    return [t.bytes(struct.pack('<2f', x, y))]


# -- boss_shot_place --------------------------------------------------------------------------------------------
def boss_shot_place(t):
    t.ret = None
    k = _next()
    _place_calls(t, _Calls(t))
    owner = _owner(t, 0)
    s = _shot(t, (0.0, 0.0, 0.0), 1, 0x11, 0, 0, 0, owner, t.rng.uniform(-8, 8))
    return [s]


# -- boss_shot_draw ---------------------------------------------------------------------------------------------
def boss_shot_draw(t):
    t.ret = None
    t.shallow = True
    k = _next()
    _cam(t)
    owner = _owner(t, 0)
    pos = (t.rng.uniform(-40, 40), t.rng.uniform(-40, 40), t.rng.uniform(-40, 40))
    s = _shot(t, pos, 1, (0x11, 0x22)[k % 2], 0, t.u32(0, 0xFFFF), t.u32(0, 7), owner, 0.0)
    return [s]


# -- boss_shot_update -------------------------------------------------------------------------------------------
def boss_shot_update(t):
    """k: its hit points gone on k % 7 == 6 (a puff and its end); near the centre on k % 5 == 1 (a hit effect and its
    end); its ring dying on k % 6 == 5; its object hit on k % 4 == 3; the stage flag 0x2C bit 1 on k % 9 == 8; else it moves"""
    t.ret = None
    k = _next()
    c = _Calls(t)
    c.replace(TASK_END, 'p')
    c.replace(ABSORB_PUFF_ONE, 'p')
    c.replace(DEBRIS_BURST, 'p')
    c.replace(SHOT_HIT_CREATE, 'ippff')
    _place_calls(t, c)
    t.poke8(STAGE_FLAG_2C, 2 if k % 9 == 8 else 0)
    cx, cy = _centre(t)
    if k % 5 == 1:
        pos = (cx + t.rng.uniform(-10, 10), cy + t.rng.uniform(-10, 10), t.rng.uniform(-5, 5))
    else:
        pos = (cx + t.rng.choice((-1, 1)) * t.rng.uniform(40, 120), cy + t.rng.uniform(-100, 100), t.rng.uniform(-5, 5))
    owner = _owner(t, 1 if k % 6 == 5 else 0)
    s = _shot(t, pos, 0 if k % 7 == 6 else t.rng.randint(1, 3), (0x10, 0x11)[k % 2], 1 if k % 4 == 3 else 0,
              t.u32(0, 0xFFFF), t.u32(0, 7), owner, t.rng.uniform(-3, 3), t.rng.uniform(-0.5, 0.5))
    return [s]


# -- boss_shot_make ---------------------------------------------------------------------------------------------
def boss_shot_make(t):
    t.ret = None
    k = _next()
    arm = t.buf(0x18 + 0x8C)
    _Calls(t).replace(TASK_CREATE, 'ppii>p', ret=0 if k % 5 == 4 else arm + 0x18)
    place = t.bytes(struct.pack('<3f', t.rng.uniform(-50, 50), t.rng.uniform(-50, 50), t.rng.uniform(-5, 5)))
    heading = t.bytes(struct.pack('<i', t.rng.randint(0, 0xFFFF)))
    return [(0x11, 0x22, 0x33)[k % 3], t.buf(16), place, heading, t.f(-1.0, 1.0)]
