"""tests for match/src/wing_pair.c (tools/difftest.py; match/GUIDE.md says how they are written)"""
import struct

from model import _Calls

STAGE = 0x8C1E7D24                       # stage_state_q: path_ang at +0x144, path_extra +0x150, path_pos +0x154
PATH_ANG, PATH_EXTRA, PATH_POS = 0x8C1E7E68, 0x8C1E7E74, 0x8C1E7E78
SHIPS, CAM = 0x8C1E7E88, 0x8C1E7E90      # the two ships' Player pointers; the camera's StageCam pointer
PLAYER_MODEL_DRAW, PLAYER_CLEAR_INPUT = 0x8C086B5C, 0x8C08705C
TABLE_POS, TABLE_VEL = 0x8C0E85C0, 0x8C0E85D8
TABLE_FRAMES = 0x8C0E85E0
# the game's tables (work/main.bin): the goal places (7, 20.5, 0) and (20, -10, 0); the velocities 0x10000 and
# -0x10000; the flares' frames 80 (colour 0), 135 (colour 1) and their holds 135 and 80
FRAMES_AT = {0: 80, 1: 135}
HOLDS_AT = {0: 135, 1: 80}
SIGS = {
    'task_end': 'p', 'snd_midi_play': 'pi>i', 'wave_create': 'pi>p', 'player_model_draw': 'p',
    'njTranslate': 'pfff', 'njRotateX': 'pi', 'njRotateY': 'pi', 'njRotateZ': 'pi', 'njGetMatrix': 'p',
    'njPushMatrixEx': '', 'njPopMatrixEx': '', 'njTranslateEx': 'p', 'flare_create': 'fppih>p',
    'charge_create': 'i', 'player_clear_input': 'i', 'wing_pair_wave_a': 'ipb12>p', 'wing_pair_wave_b': 'ipb12',
}
FRAMES = (0, 1, 0x15, 0x16, 0x17, 0x18, 0x19, 0x1A, 0x3F, 0x42, 0x5A, 0x5B, 0x60, 0x6E, 0x7B, 0x7C, 0x80)


def _ships(t, sides=None):
    """the two ships (0x134 bytes each, a Player): flags, state, colour, move speed, place, angles and heading"""
    f = t.rng.uniform
    for p in range(2):
        b = bytearray(t.rng.getrandbits(8) for _ in range(0x134))
        b[0] = t.rng.choice((0, 0x04, 0x01, 0x21, 0x0F, 0x2C, 0x24))
        b[3] = t.rng.choice((0, 1, 2, 3, 4, 5))
        b[6] = t.u32(0, 1) if sides is None else sides[p]
        struct.pack_into('<f', b, 0x3C, t.rng.choice((0.0, 0.01, 0.025, 0.03, 0.5, 1.0, -0.5)))
        struct.pack_into('<3f', b, 0x60, f(-30, 30), f(-40, 40), f(-2, 2))
        struct.pack_into('<3i', b, 0x80, t.rng.randint(-0x8000, 0x8000), t.rng.randint(-0x8000, 0x8000),
                         t.rng.randint(-0x8000, 0x8000))
        t.poke32(SHIPS + 4 * p, t.bytes(bytes(b)))
    cam = t.bytes(bytes(0x20))
    t.poke32(cam + 8, t.rng.randint(-500, 500) & 0xFFFFFFFF)
    t.pokef(cam + 0x94, f(-50, 50))
    t.poke32(CAM, cam)
    for a in (PATH_ANG, PATH_ANG + 4, PATH_ANG + 8):
        t.poke32(a, t.rng.randint(0, 0xFFFF))
    t.poke32(PATH_EXTRA, t.rng.randint(0, 0xFFFF))
    for k in range(3):
        t.pokef(PATH_POS + 4 * k, f(-30, 30))


def _work(t, n):
    """a task's work of n random bytes, with its 0x18-byte header before it; returns the work's address"""
    t.bytes(bytes(0x18))
    return t.bytes(bytes(t.rng.getrandbits(8) for _ in range(n)))


def _flare(t, state=None):
    """a flare's work (0x9C bytes, its state at +0x26), with its header before it"""
    fl = bytearray(t.rng.getrandbits(8) for _ in range(0x9C))
    fl[0x26] = state if state is not None else t.u32(0, 4)
    t.bytes(bytes(0x18))
    return t.bytes(bytes(fl))


def _pair(t, sides=None, frame=None, state=None, speed=None):
    """the pair's work (0x15C bytes, its header before it): sides, frame and state given or random, the flares,
    the waves (each a task's work) and the rest random"""
    f = t.rng.uniform
    b = bytearray(0x15C)
    b[0] = t.u32(0, 3)
    b[1] = state if state is not None else t.u32(0, 4)
    if sides is None:
        sides = (t.rng.choice((-1, 0, 1, 0, 1)), t.rng.choice((-1, 0, 1, 0, 1)))
    b[0x10] = sides[0] & 0xFF
    b[0x11] = sides[1] & 0xFF
    struct.pack_into('<h', b, 2, frame if frame is not None else t.rng.choice(FRAMES))
    struct.pack_into('<6f', b, 0x14, *[f(-30, 30) for _ in range(6)])
    struct.pack_into('<6f', b, 0x2C, *[f(-30, 30) for _ in range(6)])
    struct.pack_into('<6i', b, 0x44, *[t.rng.randint(-0x8000, 0x8000) for _ in range(6)])
    struct.pack_into('<6i', b, 0x5C, t.rng.randint(1, 0x7FFF), t.rng.randint(1, 0x7FFF), 0x10000, 0, 0, -0x10000)
    struct.pack_into('<i', b, 0x74, t.rng.randint(0, 0x200))
    struct.pack_into('<6f', b, 0x78, *[f(-30, 30) for _ in range(6)])
    struct.pack_into('<6i', b, 0x90, *[t.rng.randint(-0x8000, 0x8000) for _ in range(6)])
    struct.pack_into('<f', b, 0xA8, speed if speed is not None else t.rng.choice((0.0, 0.5, 1.9, 2.0)))
    for k in range(2):
        struct.pack_into('<I', b, 0xAC + 4 * k, _flare(t))
        struct.pack_into('<I', b, 0xB4 + 4 * k, _flare(t))
        struct.pack_into('<I', b, 0xBC + 4 * k, _work(t, 0x68))
    struct.pack_into('<6f', b, 0xC4, *[f(-30, 30) for _ in range(6)])
    struct.pack_into('<32f', b, 0xDC, *[f(-1, 1) for _ in range(32)])
    t.bytes(bytes(0x18))
    return t.bytes(bytes(b))


def _frame_for(t, i, sides, table=False):
    """a frame for ship i: the table's flare frame for its colour (table=True), or a frame of the pair's steps (the
    flares' at 7 before the charge, the charge at 1 after the frame and the burst at 0x19 after it), or any"""
    side = sides[i]
    if table and side >= 0:
        return FRAMES_AT[side] if t.u32(0, 3) else t.rng.choice(FRAMES)
    base = 0x15E if side == 0 else 0x195
    return t.rng.choice((base - 7, base + 1, base + 1, base + 0x19, base + 0x19, base + 0x19, t.rng.choice(FRAMES)))


def wing_pair_draw(t):
    # the matrix stack calls run; the ships' models (the hardware) are noted, not run
    t.shallow = True
    c = _Calls(t)
    c.replace(PLAYER_MODEL_DRAW, 'p', 0, 1)
    _ships(t)
    w = _pair(t, state=t.u32(0, 3))
    return [w]


def wing_pair_wave_a(t):
    t.ret = 'r0'
    pos = t.floats(3, -30.0, 30.0)
    rot = t.bytes(struct.pack('<3i', *[t.rng.randint(-0x8000, 0x8000) for _ in range(3)]))
    return [t.u32(0, 7), pos, rot]


def wing_pair_wave_b(t):
    t.ret = None
    pos = t.floats(3, -30.0, 30.0)
    rot = t.bytes(struct.pack('<3i', *[t.rng.randint(-0x8000, 0x8000) for _ in range(3)]))
    return [t.u32(0, 7), pos, rot]


def wing_pair_ship_apply(t):
    t.ret = None
    c = _Calls(t)
    c.replace(PLAYER_CLEAR_INPUT, 'i', 0, 2)
    i = t.u32(0, 1)
    _ships(t)
    return [i, _pair(t)]


def wing_pair_frame(t):
    t.ret = None
    t.shallow = True
    _ships(t)
    i = t.u32(0, 1)
    sides = (t.rng.choice((-1, 0, 1, 0, 1, 0, 1)), t.rng.choice((-1, 0, 1, 0, 1, 0, 1)))
    frame = _frame_for(t, i, sides)
    return [i, _pair(t, sides=sides, frame=frame)]


def wing_pair_start(t):
    t.ret = None
    _ships(t)
    i = t.u32(0, 1)
    return [i, _pair(t, sides=(t.rng.choice((-1, 0, 1)), t.rng.choice((-1, 0, 1))))]


def wing_pair_follow(t):
    t.ret = None
    _ships(t)
    i = t.u32(0, 1)
    sides = (t.rng.choice((-1, 0, 1)), t.rng.choice((-1, 0, 1)))
    frame = _frame_for(t, i, sides, table=True)
    return [i, _pair(t, sides=sides, frame=frame)]
