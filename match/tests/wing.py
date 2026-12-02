"""tests for match/src/wing.c (tools/difftest.py; match/GUIDE.md says how they are written)"""
import random
import struct

from model import _Calls
from common import ARENA

UNREACHED = {'wing_update': 'the switch tests the state, a byte read with extu.b, for under zero (cmp/pz) after testing it above 6: '
                            'a byte is never negative'}
SHIPS, CAM = 0x8C1E7E88, 0x8C1E7E90
PLAYER_MODEL_DRAW, SND_MIDI_PLAY = 0x8C086B5C, 0x8C07DD44
SIGS = {
    'task_end': 'p', 'njTranslate': 'pfff', 'njRotateX': 'pi', 'njRotateY': 'pi', 'njRotateZ': 'pi',
    'njGetMatrix': 'p', 'njPushMatrixEx': '', 'njPopMatrixEx': '', 'player_model_draw': 'p',
    'snd_midi_play': 'pi>i', 'flare_create': 'fppih>p', 'wave_create': 'pi>p',
    'aim_lerp': 'pppi>f', 'task_create': 'ppii>p', 'wing_draw_one': 'ip',
}
PROGRESS = (0, 0x1000, 0x3000, 0x6000, 0x6001, 0x7FFF, 0x8000, 0x9000, 0x4000)
FRAMES = (0, 8, 0x1E, 0x20, 0x26, 0x3C, 0x3E, 0x40, 0x5, 0x3B)


def _ships(t):
    """the two ships (0x140 bytes each): flags, state, side, move speed, place, the angles at 0x84 and 0x8C; and
    the camera (StageCam.dist at +8)"""
    f = t.rng.uniform
    for p in range(2):
        b = bytearray(t.rng.getrandbits(8) for _ in range(0x140))
        b[0] = t.rng.choice((0, 4, 0x01, 0x01, 0x21, 0x21, 0x05, 0x20, 0x10, 0x24))
        b[3] = t.rng.choice((0, 1, 2, 2, 3, 4))
        b[6] = t.u32(0, 1)
        struct.pack_into('<f', b, 0x3C, t.rng.choice((0.0, 0.01, 0.02, 0.5, 1.0, -0.5)))
        struct.pack_into('<3f', b, 0x60, f(-30, 30), f(-40, 40), f(-2, 2))
        struct.pack_into('<2i', b, 0x84, t.rng.randint(-0x8000, 0x8000), t.rng.randint(-0x8000, 0x8000))
        struct.pack_into('<i', b, 0x8C, t.rng.randint(-0x8000, 0x8000))
        t.poke32(SHIPS + 4 * p, t.bytes(bytes(b)))
    cam = t.bytes(bytes(0x20))
    t.poke32(cam + 8, t.rng.randint(-500, 500) & 0xFFFFFFFF)
    t.poke32(CAM, cam)


def _work(t, n):
    """a task's work of n random bytes, with its 0x18-byte header before it; returns the work's address"""
    t.bytes(bytes(0x18))
    return t.bytes(bytes(t.rng.getrandbits(8) for _ in range(n)))


def _wing(t, sides=None, progress=None, frame=None, state=None):
    """a wing's work (0x150 bytes, its 0x18-byte header before it): its fields random, the flares and waves made"""
    f = t.rng.uniform
    b = bytearray(0x150)
    if sides is None:
        sides = (t.rng.choice((-1, 0, 1, 0, 1)), t.rng.choice((-1, 0, 1, 0, 1)))
    b[0] = (state if state is not None else t.u32(0, 4)) & 0xFF
    b[1] = sides[0] & 0xFF
    b[2] = sides[1] & 0xFF
    struct.pack_into('<h', b, 4, frame if frame is not None else t.rng.choice(FRAMES))
    struct.pack_into('<6f', b, 8, *[f(-30, 30) for _ in range(6)])
    struct.pack_into('<6i', b, 0x20, *[t.rng.randint(-0x8000, 0x8000) for _ in range(6)])
    struct.pack_into('<6f', b, 0x38, *[f(-30, 30) for _ in range(6)])
    struct.pack_into('<6f', b, 0x50, *[f(-30, 30) for _ in range(6)])
    struct.pack_into('<6i', b, 0x68, *[t.rng.randint(-0x8000, 0x8000) for _ in range(6)])
    struct.pack_into('<6i', b, 0x80, *[t.rng.randint(-0x8000, 0x8000) for _ in range(6)])
    struct.pack_into('<i', b, 0x98, progress if progress is not None else t.rng.choice(PROGRESS))
    struct.pack_into('<6f', b, 0x9C, *[f(-30, 30) for _ in range(6)])
    struct.pack_into('<f', b, 0xB4, t.rng.choice((0.0, 0.5, -0.5, 1.5)))
    struct.pack_into('<32f', b, 0xB8, *[f(-1, 1) for _ in range(32)])
    for k in range(2):
        for off in (0x138, 0x140):
            fl = bytearray(t.rng.getrandbits(8) for _ in range(0x9C))
            fl[0x26] = t.u32(0, 4)
            struct.pack_into('<I', b, off + 4 * k, t.bytes(bytes(fl)))
        struct.pack_into('<I', b, 0x148 + 4 * k, _work(t, 0x68))
    t.bytes(bytes(0x18))
    return t.bytes(bytes(b))


def wing_draw_one(t):
    # shallow: the matrix calls and the ship's model (the hardware) are noted, not run
    t.shallow = True
    t.ret = None
    _ships(t)
    w = _wing(t, sides=(t.rng.choice((-1, 0, 1)), t.rng.choice((-1, 0, 1))))
    return [t.u32(0, 1), w]


def wing_draw(t):
    # shallow: wing_draw_one is noted for each wing (0 then 1), not run
    t.shallow = True
    t.ret = None
    return [_wing(t)]


def wing_place(t):
    return [t.u32(0, 1), _wing(t)]


def wing_place_all(t):
    t.ret = 'r0'
    return [_wing(t)]


def wing_wave_a(t):
    t.ret = 'r0'
    pos = t.floats(3, -30.0, 30.0)
    rot = t.words([t.rng.randint(0, 0xFFFF) for _ in range(3)])
    return [t.u32(0, 7), pos, rot]


def wing_wave_b(t):
    t.ret = None
    pos = t.floats(3, -30.0, 30.0)
    rot = t.words([t.rng.randint(0, 0xFFFF) for _ in range(3)])
    return [t.u32(0, 7), pos, rot]


def wing_setup(t):
    t.ret = None
    _ships(t)
    return [t.u32(0, 1), _wing(t)]


def wing_follow(t):
    t.ret = None
    _ships(t)
    return [t.u32(0, 1), _wing(t)]


def wing_stow(t):
    t.ret = None
    return [t.u32(0, 1), _wing(t)]


def wing_fly(t):
    t.ret = None
    _ships(t)
    c = _Calls(t)
    c.replace(SND_MIDI_PLAY, 'pi>i', 0, 2)
    frame = t.rng.choice((8, 0x20, 0x26, 0x3E, 0x1E, 0x3F, 0x9, 0x21, 0x27, 0x3D, 0x4, 0))
    return [t.u32(0, 1), _wing(t, frame=frame)]


def wing_spread(t):
    t.ret = None
    return [t.u32(0, 1), _wing(t, frame=t.rng.choice((0x3C, 0x3C, 0x3C, 0x3B, 0x3D, 0)))]


NJ_PUSH, NJ_POP, NJ_TRANSLATE_EX, NJ_ROTATE_X, NJ_ROTATE_Y, NJ_ROTATE_Z, NJ_CALC_POINT = (
    0x8C05A460, 0x8C05A2DC, 0x8C05D1F4, 0x8C05A9A0, 0x8C05AA34, 0x8C05AAD0, 0x8C03C5E4)
TASK_END, PLAYER_CLEAR_INPUT, CHARGE_CREATE, SND_MIDI_SPEED = 0x8C079474, 0x8C08705C, 0x8C089AC4, 0x8C07DE00
# the 25 calls of wing_update, one case each: (state, frame, whether the progress is made to reach 0x8000 this
# frame (the wing_place_all inside says done), flares for state 6: (flare of wing 0, flare of wing 1): 0 none,
# 1 alive, 2 dying)
_UPDATE_CASES = (
    (0, 0x16, 0), (0, 0x16, 0), (0, 0x15, 0), (0, 0x17, 1),
    (1, 3, 0), (1, 3, 1), (1, 3, 1), (1, 3, 0),
    (2, 0x32, 0), (2, 0x31, 0), (2, 0x32, 1), (2, 5, 1),
    (3, 0x20, 0), (3, 0x20, 1), (3, 0x1F, 1), (3, 7, 0),
    (4, 0x3C, 0), (4, 0x3B, 0),
    (5, 4, 0), (5, 4, 1), (5, 4, 1),
    (6, 0, 0, (2, 2)), (6, 0, 0, (2, 0)), (6, 0, 0, (0, 2)), (6, 0, 0, (1, 0)),
)
_SIDES = ((0, 0), (1, 1), (0, 1), (1, 0), (-1, 0), (0, -1), (-1, 1), (1, -1), (-1, -1))


def _index(t, name):
    """which of the 25 calls this is (the seed's place: the same in every run, whatever ran before)"""
    st = t.rng.getstate()
    for i in range(25):
        if random.Random(i * 7919 + len(name)).getstate() == st:
            return i
    return 0


def wing_update(t):
    # deep: the wing routines run; the matrix calls, the task end, the ships' input, the charge and the sound are
    # recorders (the point's place is put where njCalcPointEx writes it). The cases go through the states in turn
    n = _index(t, 'wing_update')
    case = _UPDATE_CASES[n]
    state, frame, done = case[:3]
    t.ret = None
    _ships(t)
    c = _Calls(t)
    for tag, addr, sig in ((1, NJ_PUSH, ''), (2, NJ_POP, ''), (4, NJ_ROTATE_X, 'pi'), (5, NJ_ROTATE_Y, 'pi'),
                           (6, NJ_ROTATE_Z, 'pi'), (7, TASK_END, 'p'), (8, PLAYER_CLEAR_INPUT, 'i'),
                           (9, CHARGE_CREATE, 'i'), (10, SND_MIDI_SPEED, 'iii'), (11, SND_MIDI_PLAY, 'pi>i')):
        c.replace(addr, sig, 0, tag)
    c.replace(NJ_TRANSLATE_EX, 'p', 0, 3, mem=((0, 3, 0, 4),))
    c.replace(NJ_CALC_POINT, '-p', 0, 12, mem=((0, 3, 0, 4),), put=((1, [0x3F800000 + n, 0x40000000, 0xC0400000 - n]),))
    sides = _SIDES[n % 9]
    if state == 6:
        sides = _SIDES[(n + 1) % 9]
    progress = {1: 0x7F40, 3: 0x7E80, 5: 0x7F00}.get(state, t.rng.choice(PROGRESS)) if done else \
        t.rng.choice((0, 0x1000, 0x6000, 0x4000))
    w = _wing(t, sides=sides, frame=frame, state=9 if n == 3 else state, progress=progress)
    t.mem[w - ARENA + 3] = t.rng.choice((0xFF, 0, 1))   # the byte after the sides: the wings are two
    t.poke32(SHIPS + 8, t.bytes(bytes(t.rng.getrandbits(8) for _ in range(0x140))))   # a third ship: not ours
    if state == 6:
        for k in range(2):
            kind = case[3][k]
            ptr = 0
            if kind:
                ptr = _work(t, 0x68)
                t.mem[ptr - ARENA - 0x17] = 1 if kind == 2 else 0
            struct.pack_into('<I', t.mem, w - ARENA + 0x138 + 4 * k, ptr)
    return [w]
