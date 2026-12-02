"""tests for match/src/bullet.c (tools/difftest.py; match/GUIDE.md says how they are written)"""
import struct

from model import _Calls

G_FRAME_RUN, CAM = 0x8C174E04, 0x8C1E7E90
RAND_SEED = 0x8C174E90                   # rand16's state: the rings and bursts draw from it (a new one each call)
EFFECT = 0x8C08C4F4                      # piece_spawn (piece_fx.c's)
SPARK_CREATE = 0x8C08C0BC                # spark_create (spark.c's): polar_point needs the matrix, so it is recorded

SIGS = {
    'task_create': 'ppii>p', 'task_end': 'p', 'rand16': '>i', 'track_start': 'pp', 'track_step': 'p>i',
    'njPushMatrixEx': '', 'njPopMatrixEx': '', 'njTranslate': 'pfff', 'njTranslateEx': 'p',
    'sprite_draw_here_nearer': 'fiipi', 'piece_spawn': 'ippff',
    'spark_create': 'iipiff',
}


def _steps(t):
    """a track's table: 1 to 3 steps (value, hold and flags); the last one ends, or starts again, or goes on"""
    n = t.u32(1, 3)
    end = t.rng.choice((0x80000000, 0x40000000, 0))
    w = []
    for i in range(n):
        flags = t.rng.choice((0, 0, 0x40000000)) if i + 1 < n else end
        w += [t.u32(0, 0xFFFFFFFF), flags | t.u32(0, 3)]
    return t.words(w)


def _bullet(t, phase=None, frames=None, spin=None, fade=None, life=None):
    """a bullet's work (0x48 bytes) with its task header (0x18) before it; its fields made from random values.
    Returns the address of the work."""
    b = bytearray(0x48)
    b[0] = life if life is not None else t.rng.choice((0xFF, 0x0C, 0x0C, 0x0B, 0x0A, 0x20, 0x05, t.u32(0, 255)))
    b[1] = frames if frames is not None else t.rng.choice((0, 1, 3, 4, 12, 20, 25, 40, 30, 60))
    b[2] = phase if phase is not None else t.rng.choice((0, 1, 1, 1, 2, 2, 3, 0x80))   # 3 and up: never made
    b[3] = t.u32(0, 1)                                                              # ex
    b[4] = fade if fade is not None else t.u32(0, 1)                                 # fade_out
    b[5] = t.rng.choice((0, 0, 0x20, 0x24, 0x30, 0xD0, 0xFF, 0x25, t.u32(0, 255)))  # glow
    b[6] = t.u32(0, 255)
    b[7] = t.u32(0, 255)
    struct.pack_into('<3f', b, 8, t.rng.uniform(-30, 30), t.rng.uniform(-40, 40), t.rng.uniform(-2, 2))
    struct.pack_into('<I', b, 0x14, t.rng.getrandbits(32))
    struct.pack_into('<3f', b, 0x18, t.rng.uniform(-2, 2), t.rng.uniform(-2, 2), t.rng.uniform(-2, 2))
    struct.pack_into('<f', b, 0x24, t.rng.uniform(0.9, 1.1))
    struct.pack_into('<2f', b, 0x28, t.rng.uniform(0.5, 2.0), t.rng.uniform(0.5, 2.0))
    struct.pack_into('<3i', b, 0x30, t.rng.randint(-0x8000, 0x8000),
                     spin if spin is not None else t.rng.choice((0, 1, 3, -3, 40, -90, 200, 63, -63, 64)),
                     t.rng.randint(-0x8000, 0x8000))
    struct.pack_into('<IIHH', b, 0x3C, _steps(t), t.rng.getrandbits(32), t.u32(0, 0), t.u32(0, 3))
    return t.bytes(bytes(0x18) + bytes(b)) + 0x18


def bullet_update(t):
    t.poke32(G_FRAME_RUN, t.rng.getrandbits(32))
    t.ret = None
    mode = t.u32(0, 5)                      # a fifth of the calls each: flying bullets, fading, ending, the rest
    if mode == 5:
        return [_bullet(t, phase=0, frames=t.rng.choice((3, 4, 2)))]
    if mode == 0:
        return [_bullet(t, phase=1, frames=t.u32(20, 60), spin=t.rng.choice((3, 40, 200, -3, -90, 0, 1, 63, -63, 63, -63, 0x3F, -0x3F)),
                        fade=t.u32(0, 1))]
    if mode == 1:
        return [_bullet(t, phase=2)]
    if mode == 2:
        return [_bullet(t, phase=1, frames=30, life=t.u32(0, 10), fade=0)]
    return [_bullet(t)]


def bullet_draw(t):
    cam = t.bytes(bytes(0x20))
    t.poke32(cam + 8, t.rng.randint(-500, 500) & 0xFFFFFFFF)     # the camera's dist
    t.poke32(CAM, cam)
    t.shallow = True
    t.ret = None
    return [_bullet(t)]


def bullet_create(t):
    _Calls(t).replace(EFFECT, 'ippff', 0, 3)
    t.ret = 'r0'
    pos = t.floats(3, -30.0, 30.0)
    vel = t.floats(3, -3.0, 3.0) if t.u32(0, 3) else 0
    return [t.u32(0, 0xFF), pos, vel, t.u32(0, 0xFFFF), t.rng.choice((0, 1, 3, -3, 40, -90, 200, 63, -63, 64)),
            t.f(-10.0, 10.0), t.f(0.9, 1.1), t.f(0.5, 2.0)]


def _seed(t):
    t.poke32(RAND_SEED, t.rng.getrandbits(32))


def _pos_vel(t):
    """a place and a speed for a ring or a burst: the place's 3 floats, a speed's 3 (or 0: none)"""
    return t.floats(3, -30.0, 30.0), (t.floats(3, -3.0, 3.0) if t.u32(0, 2) else 0)


def bullet_ring(t):
    _seed(t)
    t.ret = None
    pos, vel = _pos_vel(t)
    return [t.rng.choice((2, 0x82, 0x13, 0x26, 0x90)), pos, vel, t.u32(1, 8), t.f(-10.0, 10.0), t.f(-3.0, 3.0),
            t.f(-2.0, 2.0), t.f(0.5, 2.0), t.f(0.9, 1.1)]


def bullet_ring_a(t):
    _seed(t)
    t.ret = None
    pos, vel = _pos_vel(t)
    return [pos, vel, t.u32(1, 8), t.f(-10.0, 10.0), t.f(-3.0, 3.0), t.f(-2.0, 2.0)]


def bullet_ring_fade(t):
    _seed(t)
    t.ret = None
    pos, vel = _pos_vel(t)
    return [pos, vel, t.u32(1, 8), t.f(-10.0, 10.0), t.f(-3.0, 3.0), t.f(-2.0, 2.0)]


def _spark_log(t):
    """spark_create recorded (its log of up to 72 calls a burst: a bigger log than _Calls' 0x600 bytes)"""
    calls = _Calls(t)
    calls.cell = t.words([t.buf(0x1000)])
    calls.replace(SPARK_CREATE, 'iipiff', 0, 3)


def bullet_burst_a(t):
    _seed(t)
    _spark_log(t)
    t.ret = None
    pos, vel = _pos_vel(t)
    return [pos, vel]


def bullet_burst_b(t):
    _seed(t)
    _spark_log(t)
    t.ret = None
    pos, vel = _pos_vel(t)
    return [pos, vel, t.u32(1, 8), t.f(0.2, 2.0), t.f(0.5, 2.0)]
