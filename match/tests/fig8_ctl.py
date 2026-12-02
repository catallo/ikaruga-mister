"""tests for match/src/fig8_ctl.c (tools/difftest.py; match/GUIDE.md says how they are written). The controller's work
(0x4608 bytes, its task header (0x18) before it) is junk with the fields that steer the routine set by a case (the call's
number picks it: CASES). fig8_draw is shallow: its matrix calls, its models and hit lists are noted; the three calls that
give a result back (point_to_field, calc_point_rot, light_point) are recorders that fill it in. fig8_ring_step runs
rand16, rand_f, njSin and njCos as the game's own; what it makes (fans, seekers, wisps, pieces, sounds) is a recorder."""
import random
import struct

from model import _Calls
from common import ARENA

W = 0x4608
CAM = 0x8C1E7E90
STAGE_FLAGS = 0x8C1E7D50        # stage_state_q +0x2C: bit 2 runs the pick wait up
RAND_SEED = 0x8C174E90
GAPS = (4, 8, 12, 16, 20)
POINT_TO_FIELD, CALC_POINT_ROT, LIGHT_POINT = 0x8C079640, 0x8C079694, 0x8C07D194
FAN_MAKE, SND_SHOT_PLAY, SEEKER_CREATE, PIECE_SPAWN, WISP_AIM_A = 0x8C0C9730, 0x8C07E1B0, 0x8C091FB8, 0x8C08C4F4, 0x8C091748
SIGS = {'njPushMatrixEx': '', 'njPopMatrixEx': '', 'njTranslate': 'ifff', 'njTranslateEx': 'b12', 'njGetMatrix': 'p',
        'njSetMatrix': 'ip', 'njRotateX': 'ii', 'njRotateY': 'ii', 'njRotateZ': 'ii', 'hit_list_add': 'ip',
        'model_draw_nodes_motion': 'fiippi', 'obj_model_draw': 'iip', 'model_draw': 'ii', 'shape_points_b': 'p',
        'shape_draw': 'p'}
UNREACHED = {'fig8_draw': 'the arms loop is entered with its counter 0 and its bound 4: the first test (8C0C5670, a jump past the loop) never holds',
             'fig8_ring_step': 'the seeker loop is entered with its counter 0 and its bound 4: the first test (8C0C6024, a jump past the loop) never holds'}


def _fb(x):
    return struct.unpack('<I', struct.pack('<f', x))[0]


def _draw_cases():
    c = []
    # the sides: the hit flag, the two flag nibbles, which sides are gone
    c.append(dict(s9=1, kind=2))
    for kind in (0, 4):
        for d0 in (0, 1):
            for d1 in (0, 1):
                for f0 in (0, 0x30, 0x35, 0x01):
                    for f1 in (0, 0x40, 0x4A):
                        c.append(dict(s9=1, kind=kind, d0=d0, d1=d1, f0=f0, f1=f1))
    c.append(dict(s9=0))
    # the arms: which are gone, the lists on or off, the arm's team bit 1, the side models, the shape
    for m in range(16):
        c.append(dict(s6=1, s7=m & 1, s8=(m >> 1) & 1, s10=(m >> 2) & 1, done=m, d0=m & 1, d1=(m >> 3) & 1, teams=m * 3))
        c.append(dict(s6=0, s7=1, s8=1, s10=1 - (m & 1), d0=1, d1=0))
    c.append(dict(s6=1, s7=0, s8=0, s10=0, done=0xF, teams=0xFF))
    c.append(dict(s6=1, s7=1, s8=1, s10=1, done=0, teams=0))
    return c


CASES = _draw_cases()


def _index(t, name):
    """which call this is (the generator is seeded by it: tools/difftest.py)"""
    for s in range(len(CASES) + 64):
        if random.Random(s * 7919 + len(name)).getstate() == t.rng.getstate():
            return s
    return 0


def fig8_draw(t):
    t.shallow = True
    t.ret = None
    i = _index(t, 'fig8_draw')
    o = CASES[i % len(CASES)]
    r = t.rng
    cam = t.bytes(bytes(0xA0))
    struct.pack_into('<i', t.mem, cam - ARENA + 8, r.randint(-500, 500))
    t.poke32(CAM, cam)
    c = _Calls(t)
    c.replace(POINT_TO_FIELD, 'b12p', put=((1, [_fb(r.uniform(-30, 30)), _fb(r.uniform(-30, 30))]),))
    c.replace(CALC_POINT_ROT, 'b12-', put=((1, [_fb(r.uniform(-30, 30)) for _ in range(3)]),))
    c.replace(LIGHT_POINT, 'ib12b12ff')
    w = bytearray(r.getrandbits(8) for _ in range(W))
    for off in (0x14, 0x18, 0x1C, 0x1A0):
        struct.pack_into('<f', w, off, r.uniform(-40, 40))
    for off in (0x3F0, 0x3F4, 0x3F8, 0x430, 0x434, 0x438):
        struct.pack_into('<f', w, off, r.uniform(-40, 40))
    w[0x19E] = r.randrange(256)
    w[0x06] = o.get('s6', r.randint(0, 1))
    w[0x07] = o.get('s7', r.randint(0, 1))
    w[0x08] = o.get('s8', r.randint(0, 1))
    w[0x09] = o.get('s9', r.randint(0, 1))
    w[0x0A] = o.get('s10', r.randint(0, 1))
    for k in range(4):
        w[0x38 + k] = (o['done'] >> k) & 1 if 'done' in o else r.randint(0, 1)
        w[0x284 + 0x40 * k + 2] = (o['teams'] >> k) & 3 if 'teams' in o else r.randrange(256)
    w[0x13C] = o.get('d0', r.randint(0, 1))
    w[0x13D] = o.get('d1', r.randint(0, 1))
    struct.pack_into('<H', w, 0x3C4, (r.getrandbits(16) & ~2) | (o['kind'] if 'kind' in o else r.choice((0, 2))))
    w[0x3C7] = o.get('f0', r.randrange(256))
    w[0x407] = o.get('f1', r.randrange(256))
    return [t.bytes(bytes(0x18) + bytes(w)) + 0x18]


fig8_draw.calls = len(CASES)


def _step_cases():
    c = [(0, {}), (0, dict(timer=60)), (1, dict(timer=59)), (1, dict(timer=60)), (1, dict(timer=61)), (2, dict(timer=300)),
         (2, dict(timer=301)), (2, dict(timer=0)), (4, {}), (200, {})]
    # state 3: the pick wait (zero or not, the stage flag), where the pick starts and which arms remain
    for done in range(16):
        for pick in (0, 1, 2, 3):
            c.append((3, dict(timer=301, wait=0, done=done, pick=pick, flag=(4, 0, 3, 1)[(done + pick) % 4])))
    c += [(3, dict(timer=300, wait=0, flag=0)), (3, dict(timer=301, wait=5, flag=0)), (3, dict(timer=301, wait=-0x180, flag=4)),
          (3, dict(timer=301, wait=1, flag=0)), (3, dict(timer=0, wait=0, flag=4)), (3, dict(timer=5, wait=0, flag=0)),
          (2, dict(timer=301, wait=0, flag=4, done=0xF, pick=2))]
    # the counters: each at, just under and over its gap, for each level, with each arm's presence and the team bit
    for level in range(5):
        g = GAPS[level]
        for ca, cb, cc in ((g - 1, 0, 0), (g - 2, g // 2 - 1, g - 1), (0, g // 2 - 2, 0), (g - 1, g // 2 - 1, g - 1),
                           (g, g // 2, g), (255, 255, 255), (0, g // 2 - 1, 0), (0, 0, g - 1)):
            for done in (0, 0xF):
                c.append((3, dict(timer=0, level=level, ca=ca, cb=cb, cc=cc, done=done)))
    for sa in range(4):
        for done in range(16):
            c.append((3, dict(timer=0, level=2, ca=GAPS[2] - 1, cb=GAPS[2] // 2 - 1, cc=GAPS[2] - 1, done=done, sa=sa,
                              sb=(sa + done) % 4, sc=(sa + 1) % 4, teams=done * 5 + sa)))
    return c


STEP_CASES = _step_cases()


def _step_index(t, name):
    for s in range(len(STEP_CASES) + 64):
        if random.Random(s * 7919 + len(name)).getstate() == t.rng.getstate():
            return s
    return 0


def fig8_ring_step(t):
    t.ret = None
    r = t.rng
    state, o = STEP_CASES[_step_index(t, 'fig8_ring_step') % len(STEP_CASES)]
    t.poke32(RAND_SEED, r.getrandbits(32))
    t.poke8(STAGE_FLAGS, o.get('flag', r.choice((0, 4, 2, 6, 1, 3, 5))))
    c = _Calls(t)
    c.replace(FAN_MAKE, 'ppcc', tag=1)
    c.replace(SND_SHOT_PLAY, 'b12h', tag=2)
    c.replace(SEEKER_CREATE, 'fffcb12ii', tag=3)
    c.replace(PIECE_SPAWN, 'cpb12ff', tag=4)
    c.replace(WISP_AIM_A, 'fib12i', tag=5)
    w = bytearray(r.getrandbits(8) for _ in range(W))
    level = o.get('level', r.randint(0, 4))
    g = GAPS[level]

    def s(off, fmt, *v):
        struct.pack_into(fmt, w, off, *v)

    s(0x01, '<B', state)
    s(0x03, '<B', level)
    s(0x0C, '<H', o.get('timer', r.choice((0, 59, 60, 300, 301, 500, r.randrange(0x10000)))))
    s(0x10, '<i', r.randint(-0x20000, 0x20000))
    s(0x12C, '<f', r.choice((0.0, 1.0, 2.4999, 2.5, 3.0)))
    s(0x130, '<B', o.get('pick', r.randint(0, 3)))
    s(0x132, '<h', o.get('wait', r.choice((0, 0, 1, 0xC0, -1, 0x7FFF))))
    s(0x134, '<6B', o.get('ca', r.randint(0, g)), o.get('sa', r.randint(0, 3)), o.get('cb', r.randint(0, g)),
      o.get('sb', r.randint(0, 3)), o.get('cc', r.randint(0, g)), o.get('sc', r.randint(0, 3)))
    for k in range(4):
        w[0x38 + k] = (o['done'] >> k) & 1 if 'done' in o else r.randint(0, 1)
        w[0x286 + 0x40 * k] = (o['teams'] >> k) & 1 if 'teams' in o else r.randrange(256)
        s(0x284 + 0x40 * k, '<H', r.getrandbits(16))
    for off in range(0x3C, 0x12C, 4):
        s(off, '<f', r.uniform(-30, 30))
    return [t.bytes(bytes(0x18) + bytes(w)) + 0x18]


fig8_ring_step.calls = len(STEP_CASES)
