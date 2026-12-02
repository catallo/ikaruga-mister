"""tests for match/src/shot.c (tools/difftest.py; match/GUIDE.md says how they are written)"""
import math
import struct

from common import ARENA
from model import _Calls

STAGE_FLAGS_6 = 0x8C1E7D24 + 0x2C           # stage_state_q.flags[6] (DAT_8c1e7d50): bit 3 makes a shot's effect at once
PROBE, EFFECT, HIT_SET = 0x8C08B1E4, 0x8C08C5D0, 0x8C08A394
TASK_END = 0x8C079474
SHOT_DRAW = 0x8C088664

SIGS = {
    'task_create': 'ppii>p', 'task_end': 'p', 'FUN_8c08b1e4': '->i', 'shot_hit_create': 'ipb12ff',
    'shot_draw_q': 'p',
}


def _shot(t, pos_x=None, pos_y=None, vel_y=None, kind=None, flags6=None):
    """a shot's work with its task header before it (0x18 bytes), made from random values"""
    hdr = t.bytes(bytes(0x18))
    body = bytearray(0x64)
    body[0] = t.u32(0, 1)                                      # player
    body[1] = t.u32(0, 255) if t.u32(0, 2) == 0 else t.u32(0, 3)  # frames
    body[2] = kind if kind is not None else t.u32(0, 1)       # kind
    body[3] = t.rng.choice((0, 0, 0, 0x01, 0x02, 0x20))         # hit
    body[4] = t.rng.choice((1, 1, 0, 2, 255))                   # left (signed)
    struct.pack_into('<3f', body, 0x0C,
                     pos_x if pos_x is not None else t.rng.uniform(-32.0, 32.0),
                     pos_y if pos_y is not None else t.rng.uniform(-42.0, 42.0),
                     t.rng.uniform(-1.0, 1.0))
    struct.pack_into('<3f', body, 0x18, t.rng.uniform(-2.0, 2.0),
                     vel_y if vel_y is not None else t.rng.uniform(-2.0, 2.0), t.rng.uniform(-2.0, 2.0))
    struct.pack_into('<H', body, 0x24, t.rng.getrandbits(16))
    body[0x26] = t.u32(0, 3)                                   # draw flags
    t.bytes(bytes(body))
    return hdr + 0x18


def shot_update_q(t):
    c = _Calls(t)
    c.replace(PROBE, '-', t.rng.choice((0, 0, 0, 1, 4, 0x20)), 1)
    c.replace(EFFECT, 'ip-ff', 0, 2, mem=[(1, 3, 0, 4), (2, 3, 0, 4)])     # with its scale and size (fr4, fr5)
    t.poke8(STAGE_FLAGS_6, t.rng.choice((0, 0, 0, 0x08, 0x10, 0x0F, 0x01, 0x02)))
    t.shallow = False
    edge = t.rng.choice((0, 0, 0, 1, 1, 2, 3))
    pos_x = t.rng.choice((-30.0, 30.0, -30.0, 30.0, -30.5, 29.9)) if edge == 0 else None
    pos_y = t.rng.choice((-40.0, 40.0, -40.0, 40.0, 40.5, -40.5)) if edge == 1 else None
    return [_shot(t, pos_x, pos_y, t.rng.choice((0.0, 0.5, -1.0, 3.5, -0.25)) if edge == 2 else None,
                  kind=None)]


def shot_create_q(t):
    c = _Calls(t)
    pos = t.floats(3, -30.0, 30.0)
    vel = t.floats(3, -3.0, 3.0)
    t.ret = 'r0'
    return [t.u32(0, 1), t.rng.getrandbits(32), pos, vel, t.u32(0, 2)]


def angle_diff(t):
    t.ret = 'r0'
    b = t.rng.choice((0, 0x8000, 0x7FFF, 0xFFFF, t.u32(0, 0xFFFF)))
    d = t.rng.choice((0, 1, -1, 0x7FFF, 0x8000, -0x7FFF, -0x8000, 0x7FFE, -0x7FFE, 0x8001, -0x8001,
                      t.u32(-0x9000, 0x9000)))
    a = (b + d) & 0xFFFF
    if t.u32(0, 1):
        a |= t.u32(0, 0xFFFF) << 16                 # the bits above an angle's 16 are not read
    return [a, b]


# ---- the homing laser (laser_create, laser_update, laser_draw)
import itertools

STAGE, SHIPS, CAM = 0x8C1E7D24, 0x8C1E7E88, 0x8C1E7E90
AC44, AE30, AF48, AF8C, ADB0, ADF0 = 0x8C08AC44, 0x8C08AE30, 0x8C08AF48, 0x8C08AF8C, 0x8C08ADB0, 0x8C08ADF0
EFFECT4F4, HITLIST = 0x8C08C4F4, 0x8C08A5E4
PUSH, POP, ROTZ, CALCPT, CALCSCR, TRANSLATE = 0x8C05A460, 0x8C05A2DC, 0x8C05AAD0, 0x8C03C5E4, 0x8C03C600, 0x8C05D18C
DRAW_BLEND, SPRITE_TEX = 0x8C07AFB0, 0x8C07B044
TEX_START, TEX_DATA, TEX_END = 0x8C056C44, 0x8C056C98, 0x8C056C72

SIGS.update({'FUN_8c08a394': 'piiipi', 'FUN_8c08ac44': 'pi>i', 'FUN_8c08adb0': 'ii'})


def _calls(t):
    """_Calls with a longer log (the laser's calls note many values)"""
    c = _Calls(t)
    c.cell = t.words([t.buf(0x4000)])
    return c


def _cam(t):
    cam = t.buf(0x20)
    struct.pack_into('<i', t.mem, cam - ARENA + 8, t.rng.choice((0, 10, 100, 300, -50)))
    t.poke32(CAM, cam)


def laser_create(t):
    c = _calls(t)
    c.replace(AC44, 'pi', t.rng.choice((0xFF, 0xFF, 3, 0x80, 0)), 1, mem=[(0, 3, 0, 4)])
    c.replace(ADB0, 'ii', 0, 2)
    _cam(t)
    pos = t.floats(3, -30.0, 30.0)
    return [t.f(0.0, 4.0), t.u32(0, 1), t.rng.getrandbits(32), pos,
            t.rng.choice((0, 0x4000, -0x4000, 0x8000, -0x8000, 1, -1, 0x10000, t.u32(-0x20000, 0x20000)))]


def _ships(t, states):
    for i, st in enumerate(states):
        ship = t.buf(0x134)
        t.mem[ship - ARENA + 3] = st
        struct.pack_into('<2f', t.mem, ship - ARENA + 0x6C, t.rng.uniform(-1.0, 1.0), t.rng.uniform(-1.0, 1.0))
        t.poke32(SHIPS + 4 * i, ship)


def _laser(t, state=0, delay=0, target=0xFF, hit_state=0, hit_flags=0, ln=5, life=0xFF, dr=0, head=2, turn=0x400,
           pos=None, heading=None, speed=None, aim=None):
    """a laser's work (the task's header before it)"""
    hdr = t.bytes(bytes(0x18))
    b = bytearray(0x284)
    b[0] = t.u32(0, 1)
    b[1], b[2], b[3], b[4] = target, dr, state, head
    b[5] = ln & 0xFF
    b[6], b[7] = life, delay
    struct.pack_into('<i', b, 8, turn)
    struct.pack_into('<i', b, 0xC, heading if heading is not None else t.u32(-0x30000, 0x30000))
    struct.pack_into('<i', b, 0x10, aim if aim is not None else t.u32(-0x30000, 0x30000))
    struct.pack_into('<f', b, 0x14, speed if speed is not None else t.rng.uniform(0.2, 4.0))
    x, y = pos if pos is not None else (t.rng.uniform(-28.0, 28.0), t.rng.uniform(-38.0, 38.0))
    struct.pack_into('<3f', b, 0x18, x, y, t.rng.uniform(-1.0, 1.0))
    struct.pack_into('<3f', b, 0x24, t.rng.uniform(-1.0, 1.0), t.rng.uniform(-1.0, 1.0), 0.0)
    b[0x32], b[0x33] = hit_flags, hit_state
    b[0x3D] = t.u32(0, 255)
    for k in range(16):
        struct.pack_into('<2f', b, 0x70 + 8 * k, x + t.rng.uniform(-3.0, 3.0), y + t.rng.uniform(-3.0, 3.0))
    for k in range(33):
        struct.pack_into('<3f', b, 0xF0 + 12 * k, t.rng.uniform(-30.0, 30.0), t.rng.uniform(-40.0, 40.0), -100.0)
    struct.pack_into('<2f', b, 0x27C, t.rng.uniform(0.0, 1.0), t.rng.uniform(0.0, 0.2))
    t.bytes(bytes(b))
    return hdr + 0x18


# laser_update's cases, in turn: (state, delay, target, hit_state, hit_flags, flags[6], alive, in use, nearest,
# the target's place (near, far), len, life, dir, head, turn, position, ship state)
UPD = [
    (0, 0, 0xFF, 0, 0, 8, 0, 0, 0xFF, 'far', 5, 0xFF, 0, 2, 0x400, None, 2),         # the stage's flag: effect 4
    (0, 0, 3, 0, 1, 8, 1, 0, 0xFF, 'far', 2, 0xFF, 0, 2, 0x400, None, 2),            # effect 0; target alive: unlock; len 1: ends
    (1, 0, 3, 0x80, 1, 0, 0, 0, 0xFF, 'far', 8, 0xFF, 0, 5, 0x400, None, 2),         # ended, hit: effect 0
    (1, 0, 0xFF, 0x80, 0, 0, 0, 0, 0xFF, 'far', 3, 0xFF, 0, 0, 0x400, None, 2),      # ended, hit: effect 4
    (1, 0, 4, 0, 0, 0, 1, 0, 0xFF, 'far', 9, 0xFF, 0, 15, 0x400, None, 2),           # ended, target alive: unlock
    (2, 0, 0xFF, 0, 0, 0, 0, 0, 0xFF, 'far', 6, 0x50, 0, 3, 0x400, None, 2),         # fading
    (2, 0, 0xFF, 0, 0, 0, 0, 0, 0xFF, 'far', 6, 8, 0, 3, 0x400, None, 2),            # fading, life out: ends
    (2, 0, 0xFF, 0, 0, 0, 0, 0, 0xFF, 'far', 2, 0x50, 0, 3, 0x400, None, 2),         # fading, len 1: ends
    (0, 5, 4, 0, 0, 0, 0, 1, 7, 'far', 5, 0xFF, 0, 3, 0x400, None, 2),               # delay: target gone (in use), a new one
    (0, 5, 4, 0, 1, 0, 0, 0, 0xFF, 'far', 17, 0xFF, 0, 0, 0x400, None, 3),           # delay: gone (not in use), none; ship out
    (0, 3, 0xFF, 0, 0, 0, 0, 0, 0xFF, 'far', 1, 0xFF, 0, 4, 0x400, None, 1),         # delay: none, none found
    (0, 3, 6, 0, 0, 0, 1, 0, 0xFF, 'far', 16, 0xFF, 0, 15, 0x400, None, 2),          # delay: the target is alive
    (0, 0, 0xFF, 0, 0, 0, 0, 0, 0xFF, 'far', 5, 0xFF, 0, 2, 0x400, (-31.0, 3.0), 2),  # off the field: left
    (0, 0, 0xFF, 0, 0, 0, 0, 0, 0xFF, 'far', 4, 0xFF, 0, 2, 0x400, (31.0, 3.0), 2),
    (0, 0, 0xFF, 0, 0, 0, 0, 0, 0xFF, 'far', 4, 0xFF, 0, 2, 0x400, (3.0, -41.0), 2),
    (0, 0, 0xFF, 0, 0, 0, 0, 0, 0xFF, 'far', 4, 0xFF, 0, 2, 0x400, (3.0, 41.0), 2),
    (0, 0, 0xFF, 0, 0, 0, 0, 0, 0xFF, 'far', 4, 0xFF, 0, 2, 0x400, None, 2),         # nothing to aim at: flies on
    (0, 0, 0xFF, 0, 0, 0, 0, 0, 5, 'near', 4, 0xFF, 0, 2, 0x400, None, 2),           # a target near the heading: locks
    (0, 0, 0xFF, 0, 0, 0, 0, 0, 5, 'far', 4, 0xFF, 1, 2, 0x1F00, None, 2),           # one not near the heading
    (0, 0, 9, 0, 0, 0, 1, 0, 0xFF, 'near', 16, 0xFF, 1, 2, 0x2000, None, 2),         # target alive, near: stops on it
    (0, 0, 9, 0, 0, 0, 1, 0, 0xFF, 'far', 12, 0xFF, 2, 2, 0x80, None, 2),            # alive, far
    (0, 0, 9, 0, 0, 0, 0, 1, 0xFF, 'far', 3, 0xFF, 0, 2, 0x400, None, 2),            # gone (in use), none found
    (0, 0, 9, 0, 0, 0, 0, 0, 2, 'near', 7, 0xFF, 2, 7, 0x1000, None, 2),             # gone (not in use), one found
    (0, 0, 9, 0, 0, 0, 1, 0, 0xFF, 'near', 0, 0xFF, 0, 2, 0x1FF0, None, 2),          # len 0
    (0, 0, 9, 0, 0, 0, 1, 0, 0xFF, 'far', 1, 0xFF, 1, 2, 0x2100, None, 2),
    (0, 0, 0xFF, 0, 0, 0, 0, 0, 0xFF, 'far', 15, 0xFF, 2, 2, 0x300, None, 2),
]
_upd = itertools.cycle(UPD)


def laser_update(t):
    st, dl, tg, hs, hf, f6, a48, a8c, nid, tpm, ln, lf, dr, hd, tn, pos, ship = next(_upd)
    c = _calls(t)
    x, y = pos if pos is not None else (t.rng.uniform(-28.0, 28.0), t.rng.uniform(-38.0, 38.0))
    off = (t.rng.uniform(-0.8, 0.8), t.rng.uniform(-0.8, 0.8)) if tpm == 'near' else (t.rng.uniform(10, 25), 20.0)
    heading = None
    if tg == 0xFF and nid != 0xFF and dl == 0:      # the nearest target is taken if it is within 0x2000 of the heading
        want = int(math.atan2(-off[0], off[1]) * 10430.378)
        heading = want + (0x800 if tpm == 'near' else 0x6000)
    aim = None
    if tg != 0xFF and a48 and dl == 0:              # a target alive: its direction is the aim; the heading near it or not
        want = int(math.atan2(-off[0], off[1]) * 10430.378)
        heading = want + t.rng.choice((0x200, -0x200, 0x5000, -0x5000))
    elif tg == 0xFF and nid == 0xFF and tn >= 0x300:
        heading = t.u32(-0x30000, 0x30000)
        aim = heading + t.rng.choice((0x100, -0x100, 0x1800, -0x1800, 0x7000, -0x7000))
    w = _laser(t, st, dl, tg, hs, hf, ln, lf, dr, hd, tn, (x, y), heading, None, aim)
    tp = t.values([x + off[0], y + off[1], 0.0])
    c.replace(AC44, 'pi', nid, 1, mem=[(0, 3, 0, 4)])
    c.replace(AE30, 'i', tp, 2)
    c.replace(AF48, 'i', a48, 3)
    c.replace(AF8C, 'i', a8c, 4)
    c.replace(ADB0, 'ii', 0, 5)
    c.replace(ADF0, 'ii', 0, 6)
    c.replace(EFFECT4F4, 'ffiip', 0, 7, mem=[(2, 3, 0, 4)])
    c.replace(PUSH, '', 0, 8)
    c.replace(POP, '', 0, 9)
    c.replace(ROTZ, 'pi', 0, 10)
    c.replace(CALCPT, '--', 0, 11, mem=[(0, 3, 0, 4)],
              put=[(1, [struct.unpack('<I', struct.pack('<f', t.rng.uniform(-1.0, 1.0)))[0],
                        struct.unpack('<I', struct.pack('<f', t.rng.uniform(-1.0, 2.0)))[0], 0])])
    c.replace(TASK_END, 'p', 0, 12)
    t.poke8(STAGE + 0x2C, f6)
    _ships(t, (ship, t.rng.choice((0, 3, 4))))
    return [w]


# laser_draw's cases: (state, hit_state, target, len, hit_flags)
DRW = [(0, 0, 0xFF, 5, 0), (0, 0x80, 3, 20, 2), (0, 0, 3, 16, 2), (1, 0, 3, 15, 0), (0, 0x80, 0xFF, 2, 0),
       (2, 0, 0xFF, 1, 0), (0, 0, 7, 3, 2), (2, 0x80, 9, 0, 2), (0, 0, 9, -3, 0), (1, 0, 0xFF, 31, 0)]
_drw = itertools.cycle(DRW)


def laser_draw(t):
    st, hs, tg, ln, hf = next(_drw)
    c = _calls(t)
    w = _laser(t, st, 0, tg, hs, hf, ln, t.rng.choice((0xFF, 0x80, 0x10)))
    state = 1 if st == 0 and hs & 0x80 else st
    n = (ln << 1 if ln < 16 else 32) if ln >= 2 else 0
    fl = lambda: struct.unpack('<I', struct.pack('<f', t.rng.uniform(-200.0, 200.0)))[0]
    c.replace(PUSH, '', 0, 1)
    c.replace(TRANSLATE, 'pfff', 0, 2)
    c.replace(HITLIST, 'ip', 0, 3)
    c.replace(POP, '', 0, 4)
    c.replace(CALCPT, '--', 0, 5, mem=[(0, 3, 0, 4)], put=[(1, [fl(), fl(), fl()])])
    c.replace(CALCSCR, '---', 0, 6, mem=[(0, 3, 0, 4)], put=[(1, [fl()]), (2, [fl()])])
    c.replace(DRAW_BLEND, 'i', 0, 7)
    c.replace(SPRITE_TEX, 'ii', 0, 8)
    c.replace(TEX_START, 'i', 0, 9)
    c.replace(TEX_DATA, '-i', 0, 10, mem=[(0, 6 * n, 0, 4)])
    c.replace(TEX_END, '', 0, 11)
    _cam(t)
    return [w]
