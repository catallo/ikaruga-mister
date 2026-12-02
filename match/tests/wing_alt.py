"""tests for match/src/wing_alt.c (tools/difftest.py; match/GUIDE.md says how they are written). The draws are shallow:
the matrix calls, the path's transform and the ship's model (the hardware) are noted with their arguments (SIGS); the
camera's mode (its byte at 0: 0 the path, 1 the distance, 2 neither) and the path's numbers are poked. The place and
the waves run."""
import struct

from model import _Calls  # noqa: F401  (the shared recorder, for later)

SHIPS, CAM = 0x8C1E7E88, 0x8C1E7E90
STAGE = 0x8C1E7D24                          # stage_state_q: path_ang[3] at +0x144, path_extra +0x150, path_pos +0x154
PLAYER_MODEL_DRAW = 0x8C086B5C
SIGS = {
    'njTranslateEx': 'p', 'njTranslate': 'ifff', 'njRotateX': 'pi', 'njRotateY': 'pi', 'njRotateZ': 'pi',
    'njGetMatrix': 'p', 'njPushMatrixEx': '', 'njPopMatrixEx': '', 'player_model_draw': 'p',
    'wave_create': 'pi>p', 'wing_alt_draw_one': 'ip',
}
PROGRESS = (0, 0x1000, 0x3000, 0x6000, 0x6001, 0x7FFF, 0x8000, 0x9000, 0x4000)


def _ships(t):
    """the two ships (0x140 bytes each): flags, state, and the places and angles; the camera's distance at +8"""
    f = t.rng.uniform
    for p in range(2):
        b = bytearray(t.rng.getrandbits(8) for _ in range(0x140))
        b[0] = t.rng.choice((0, 4, 0x01, 0x21, 0x05, 0x20, 0x10, 0x24))
        b[3] = t.rng.choice((0, 1, 2, 2, 3, 4))
        t.poke32(SHIPS + 4 * p, t.bytes(bytes(b)))


def _path(t):
    """the stage's path (the camera's path numbers): three angles, the fourth number and the place"""
    for k in range(3):
        t.poke32(STAGE + 0x144 + 4 * k, t.rng.randint(-0x8000, 0x8000) & 0xFFFFFFFF)
    t.poke32(STAGE + 0x150, t.rng.randint(-0x8000, 0x8000) & 0xFFFFFFFF)
    for k in range(3):
        t.poke32(STAGE + 0x154 + 4 * k, struct.unpack('<I', struct.pack('<f', t.rng.uniform(-30, 30)))[0])


def _cam(t, mode):
    """the camera's work: its mode byte (0 the path, 1 the distance, 2 neither) and the distance at +8"""
    cam = bytearray(0x20)
    cam[0] = mode
    struct.pack_into('<i', cam, 8, t.rng.randint(-500, 500))
    t.poke32(CAM, t.bytes(bytes(cam)))


def _work(t, n):
    """a task's work of n random bytes, with its 0x18-byte header before it; returns the work's address"""
    t.bytes(bytes(0x18))
    return t.bytes(bytes(t.rng.getrandbits(8) for _ in range(n)))


def _wing(t, sides=None, progress=None):
    """a wing's work (0x15C bytes, the header before it): the sides, the places and angles, the start and goal,
    the progress, the waves' places and the matrices"""
    f = t.rng.uniform
    b = bytearray(0x15C)
    if sides is None:
        sides = (t.rng.choice((-1, 0, 1, 0, 1)), t.rng.choice((-1, 0, 1, 0, 1)))
    b[0] = t.u32(0, 4)
    b[1] = sides[0] & 0xFF
    b[2] = sides[1] & 0xFF
    struct.pack_into('<h', b, 4, t.u32(0, 0x40))
    struct.pack_into('<6f', b, 0x08, *[f(-30, 30) for _ in range(6)])
    struct.pack_into('<6i', b, 0x20, *[t.rng.randint(-0x8000, 0x8000) for _ in range(6)])
    struct.pack_into('<6f', b, 0x3C, *[f(-30, 30) for _ in range(6)])
    struct.pack_into('<6f', b, 0x54, *[f(-30, 30) for _ in range(6)])
    struct.pack_into('<6i', b, 0x6C, *[t.rng.randint(-0x8000, 0x8000) for _ in range(6)])
    struct.pack_into('<6i', b, 0x84, *[t.rng.randint(-0x8000, 0x8000) for _ in range(6)])
    struct.pack_into('<i', b, 0x9C, progress if progress is not None else t.rng.choice(PROGRESS))
    struct.pack_into('<6f', b, 0xA8, *[f(-30, 30) for _ in range(6)])
    struct.pack_into('<f', b, 0xC0, t.rng.choice((0.0, 0.5, -0.5)))
    struct.pack_into('<32f', b, 0xC4, *[f(-1, 1) for _ in range(32)])
    return _work_bytes(t, b)


def _work_bytes(t, b):
    t.bytes(bytes(0x18))
    return t.bytes(bytes(b))


def wing_alt_draw_one(t):
    # shallow: the matrix calls, the path and the ship's model are noted, not run
    t.shallow = True
    t.ret = None
    k = t.u32(0, 2)
    _ships(t)
    _path(t)
    _cam(t, (k + t.u32(0, 1)) % 3)
    w = _wing(t, sides=(t.rng.choice((-1, 0, 1)), t.rng.choice((-1, 0, 1))))
    return [t.u32(0, 1), w]


def wing_alt_draw(t):
    # shallow: wing_alt_draw_one is noted for each wing (0 then 1), not run
    t.shallow = True
    t.ret = None
    return [_wing(t)]


def wing_alt_place(t):
    t.ret = None
    return [t.u32(0, 1), _wing(t)]


def wing_alt_place_all(t):
    t.ret = 'r0'
    return [_wing(t)]


def wing_alt_wave_a(t):
    t.ret = 'r0'
    pos = t.floats(3, -30.0, 30.0)
    rot = t.words([t.rng.randint(0, 0xFFFF) for _ in range(3)])
    return [t.u32(0, 7), pos, rot]


def wing_alt_wave_b(t):
    t.ret = 'r0'
    pos = t.floats(3, -30.0, 30.0)
    rot = t.words([t.rng.randint(0, 0xFFFF) for _ in range(3)])
    return [t.u32(0, 7), pos, rot]
