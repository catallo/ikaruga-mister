"""tests for match/src/trail_shot.c (tools/difftest.py; match/GUIDE.md says how they are written)"""
import struct

from model import _Calls

STAGE_FLAGS = 0x8C1E7D50            # stage_state_q +0x2C
SHIPS = 0x8C1E7E88                  # DAT_8c1e7e88: the two ships' works
CAM = 0x8C1E7E90                    # DAT_8c1e7e90: the camera's work (dist at +8)
FRAME_RUN = 0x8C174E04              # g_frame_run
SIGS = {
    'task_create': 'ppii>p', 'task_end': 'p', 'njPushMatrixEx': '', 'njPopMatrixEx': '', 'njTranslate': 'pfff',
    'sprite_draw_here_z': 'fiib8i', 'sprite_draw_here': 'iib8i', 'hit_list_add': 'ip',
    'polar_point': 'fip', 'atan2f': 'ff>f', 'aim_turn': 'piii>i', 'angle_diff': 'ih>i', 'power_add': 'ii',
    'player_hit_set': 'iff', 'puff_grow_create': 'cp', 'puff_shrink_create': 'ccp', 'rand_f': '>f',
    'rand16': '>i', 'aim_player_index': 'p>i', 'obj_init': 'piiipp',
}


def _ship(t):
    """a ship's work: its place (+0x60) a finite number, the rest junk"""
    b = bytearray(t.rng.randrange(256) for _ in range(0x80))
    struct.pack_into('<3f', b, 0x60, t.rng.uniform(-30, 30), t.rng.uniform(-40, 40), t.rng.uniform(-2, 2))
    return t.bytes(bytes(b))


def _shot(t, state=0, flag=0, hp=None, colour=None, scale=None, scale_to=None, speed=None, count=None,
          pos=None, team=None, life=None):
    """a trail shot's work (0x94 bytes) with its task header (0x18) before it; returns the work's address"""
    b = bytearray(t.rng.randrange(256) for _ in range(0x94))
    b[1] = state
    b[2] = life if life is not None else t.u32(0, 255)
    b[3] = colour if colour is not None else t.u32(0, 255)
    b[4] = t.u32(0, 1)
    px, py = pos if pos is not None else (t.rng.uniform(-25, 25), t.rng.uniform(-35, 35))
    struct.pack_into('<3f', b, 8, px, py, t.rng.uniform(-1, 1))
    sc = scale if scale is not None else t.rng.uniform(0.0, 1.5)
    struct.pack_into('<2f', b, 0x14, sc, sc)
    struct.pack_into('<2f', b, 0x1C, t.rng.uniform(0, 2), t.rng.uniform(0, 2))
    struct.pack_into('<i', b, 0x24, t.rng.getrandbits(16))
    struct.pack_into('<i', b, 0x28, t.u32(0, 0xFFFF))
    struct.pack_into('<f', b, 0x2C, scale_to if scale_to is not None else t.rng.uniform(0.3, 1.1))
    struct.pack_into('<3f', b, 0x30, t.rng.uniform(-2, 2), t.rng.uniform(-2, 2), 0.0)
    struct.pack_into('<i', b, 0x3C, speed if speed is not None else t.rng.choice((0, 12, 0x1C0, 0x1F0, 0x40)))
    struct.pack_into('<3f', b, 0x40, t.rng.uniform(-30, 30), t.rng.uniform(-40, 40), 0.0)
    struct.pack_into('<H', b, 0x4C, 0)
    b[0x4E] = team if team is not None else t.rng.choice((0x11, 0x22, 0x23))
    b[0x4F] = flag
    struct.pack_into('<H', b, 0x54, hp if hp is not None else t.rng.choice((0, 3, 5)))
    struct.pack_into('<i', b, 0x8C, t.rng.getrandbits(16))
    struct.pack_into('<H', b, 0x90, count if count is not None else t.u32(0, 130))
    return t.bytes(bytes(0x18) + bytes(b)) + 0x18


def _env(t):
    t.poke32(SHIPS, _ship(t))
    t.poke32(SHIPS + 4, _ship(t))
    t.poke32(FRAME_RUN, t.rng.getrandbits(32))
    t.poke8(STAGE_FLAGS, t.rng.choice((0, 0, 0, 0, 0x2C)))


POLAR_POINT, OBJ_INIT = 0x8C0796E0, 0x8C08A394
POWER_ADD, PLAYER_HIT_SET, ANGLE_DIFF = 0x8C082D78, 0x8C0884A8, 0x8C088B00


def trail_shot_update(t):
    t.ret = None
    _env(t)
    calls = _Calls(t)
    calls.replace(POLAR_POINT, 'fip', 0)                     # polar_point works on the matrix: noted, not run
    calls.replace(POWER_ADD, 'ii', 0)                        # the ship's power and hit values: noted, not run
    calls.replace(PLAYER_HIT_SET, 'iff', 0)
    # the angle to the ship: near it (the turn is close), or the other way round (a negative difference)
    calls.replace(ANGLE_DIFF, 'ih>i', t.rng.choice((0x100, 0x2000, -0x100 & 0xFFFFFFFF, 0x7FF0)))
    k = t.rng.choice((0, 1, 2, 3, 4, 4, 5, 5, 6, 7, 7, 8, 9, 10, 10, 11, 12))
    if k in (11, 12):
        # far from the ship: the scale aims at 0.75 (up toward it from below, or down to it from above)
        calls.replace(ANGLE_DIFF, 'ih>i', 0x7FF0)
        return [_shot(t, state=1, count=t.rng.choice((0x3C, 5)), flag=0, speed=0,
                      scale_to=(0.7 if k == 11 else 0.9))]
    if k == 0:
        return [_shot(t, pos=(40.0, 0.0))]                         # off the field: ends
    if k == 1:
        return [_shot(t, state=2, colour=t.u32(0, 0x20), scale=t.rng.uniform(0.0, 0.7))]    # low: ends
    if k == 2:
        return [_shot(t, state=2, colour=t.u32(0x21, 255), scale=t.rng.uniform(0.0, 0.7))]  # fades on
    if k == 3:
        return [_shot(t, state=2, scale=t.rng.uniform(0.8, 1.5))]
    if k == 4:
        return [_shot(t, state=0, scale_to=t.rng.choice((0.3, 0.5, 0.8, 0.9)), flag=0)]    # to state 1, or down
    if k == 5:
        calls.replace(ANGLE_DIFF, 'ih>i', -0x100 & 0xFFFFFFFF)     # a negative difference: taken as its size
        return [_shot(t, state=1, count=t.rng.choice((0, 5, 0x3B, 0x3C, 100)), flag=0,
                      speed=t.rng.choice((0, 0x100, 0x1C0, 0x1F0)), scale_to=t.rng.choice((0.2, 0.9, 0.996, 1.01, 1.2, 0.76)))]
    if k == 10:
        # the angle near the ship (the scale aims at 1.0): the scale is clamped to 1.0 from either side
        calls.replace(ANGLE_DIFF, 'ih>i', 0x100)
        return [_shot(t, state=1, count=t.rng.choice((0x3C, 100, 0xFFFF)), flag=0, speed=t.rng.choice((0x100, 0x1F0)),
                      scale_to=1.01)]
    if k == 6:
        t.poke8(STAGE_FLAGS, 0)
        return [_shot(t, state=t.u32(0, 1), flag=t.rng.choice((0x08, 0x01, 0x09, 0x0C)), hp=t.u32(0, 1) * 4)]
    if k == 7:
        t.poke8(STAGE_FLAGS, 2)
        return [_shot(t, state=t.u32(0, 1))]
    if k == 8:
        return [_shot(t, state=t.u32(0, 1), life=t.u32(0xF0, 255), flag=0)]
    return [_shot(t, state=3, flag=0)]                               # past the three states: nothing moves


def trail_shot_draw(t):
    cam = t.bytes(bytes(0x20))
    t.poke32(cam + 8, t.rng.randint(-500, 500) & 0xFFFFFFFF)
    t.poke32(CAM, cam)
    t.shallow = True
    t.ret = None
    return [_shot(t, team=t.rng.choice((0x11, 0x22, 0x21, 0x23)))]


def trail_shot_create(t):
    _env(t)
    _Calls(t).replace(OBJ_INIT, 'piiipp', 0)                 # the hit object's set-up: noted with its two part lists (stack)
    t.ret = None
    pos = t.floats(3, -30.0, 30.0)
    return [t.f(0.0, 2.0), t.u32(0, 1), pos, t.u32(0, 0xFFFF)]
