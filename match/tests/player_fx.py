"""tests for match/src/player_fx.c (tools/difftest.py; match/GUIDE.md says how they are written)"""
import struct

from common import ARENA
from model import _Calls

SHIPS = 0x8C1E7E88              # the ships' work, by player: 4-byte pointers
CAMERA = 0x8C1E7E90             # the camera's work (StageCam): +8 its dist (a float)
G_FRAME_RUN = 0x8C174E04
RAND_SEED = 0x8C174E90          # rand16's state (rand_f and rand16 run for real)
SPARK_CREATE = 0x8C08C0BC
DRAW_COLOR_A = 0x8C0DD998

SIGS = {
    'njTranslate': 'pfff', 'njPushMatrixEx': '', 'njPopMatrixEx': '',
    'sprite_draw_here_z': 'fiib8i',
    'sparks_burst_q': 'ipiiffffi',
    'FUN_8c08bcac': 'pb12ifff', 'FUN_8c08be38': 'pb12iff',
    'task_create': 'ppii>p', 'task_end': 'p', 'rand16': '>i',
    'hit_spark_create': 'i',
}


def _work(t, body):
    """a task's work (with its 0x18-byte header before it), the bytes given; returns its address"""
    return t.bytes(bytes(0x18) + body) + 0x18


def _camera(t):
    cam = t.buf(0x40)
    struct.pack_into('<f', t.mem, cam - ARENA + 8, t.rng.uniform(-200.0, 200.0))
    t.poke32(CAMERA, cam)


def _ship(t, pl, vals):
    """a ship's work of 0x134 bytes: the player at +2, the place at +0x60"""
    body = bytearray(t.rng.randrange(256) for _ in range(0x134))
    body[2] = pl
    struct.pack_into('<3f', body, 0x60, *vals)
    return t.bytes(bytes(body))


def player_hit_set(t):
    for pl in (0, 1):
        t.poke32(SHIPS + 4 * pl, _ship(t, pl, [t.rng.uniform(-50, 50) for _ in range(3)]))
    return [t.u32(0, 1), t.f(-50, 50), t.f(-50, 50)]


def hit_fx_update(t):
    state = t.rng.choice((0, 1, 2, 3, 0x7F))
    body = struct.pack('<B3xfII3f2f', state, t.rng.uniform(-3, 3), t.rng.choice((0x810000, 0x840000)),
                       t.rng.choice((0x10B02, 0x10B00)), *[t.rng.uniform(-100, 100) for _ in range(5)])
    return [_work(t, body)]


def hit_fx_draw(t):
    t.shallow = True
    _camera(t)
    body = struct.pack('<B3xfII3f2f', 0, 0.0, t.rng.choice((0x810000, 0x1840000)), t.u32(0x10B00, 0x10B02),
                       *[t.rng.uniform(-100, 100) for _ in range(5)])
    return [_work(t, body)]


def hit_fx_create(t):
    return [t.u32(0, 255), t.floats(3, -100, 100), t.u32(0, 1), t.u32(0, 1)]


def hit_spark_update(t):
    t.shallow = True
    t.poke32(G_FRAME_RUN, t.u32(0, 7))
    timer = t.rng.choice((3.0, 2.5, 2.0, 1.5, 1.0))
    body = struct.pack('<B3x4fI', t.rng.choice((0x10, 0x30, 0x31, 0x40, 0x80)),
                       *[t.rng.uniform(-100, 100) for _ in range(3)], timer, t.u32(0, 0xFFFF))
    return [_work(t, body)]


def hit_spark_draw(t):
    t.shallow = True
    _camera(t)
    t.poke32(DRAW_COLOR_A, t.u32(0, 0xFFFFFFFF))
    body = struct.pack('<B3x4fI', t.rng.choice((0x10, 0x30, 0xFF)),
                       *[t.rng.uniform(-100, 100) for _ in range(3)], t.rng.uniform(0, 3), t.u32(0, 0xFFFF))
    return [_work(t, body)]


def hit_spark_create(t):
    t.shallow = True
    pl = t.u32(0, 1)
    t.poke32(SHIPS + 4 * pl, _ship(t, pl, [t.rng.uniform(-50, 50) for _ in range(3)]))
    return [pl]


def ship_burst(t):
    t.shallow = True
    pl = t.u32(0, 1)
    ship = _ship(t, pl, [t.rng.uniform(-50, 50) for _ in range(3)])
    t.poke32(SHIPS + 4 * pl, ship)
    return [ship]


def sparks_burst_q(t):
    t.poke32(RAND_SEED, t.rng.getrandbits(32))
    calls = _Calls(t)
    calls.replace(SPARK_CREATE, 'iipiff', 0, 3)
    t.ret = None
    pos = t.floats(3, -30.0, 30.0)
    kind = t.rng.choice((4, 0, 0x1FF, t.u32(0, 0xFF)))
    base = t.rng.choice((0, 0x8000, t.u32(0, 0xFFFF)))
    mask = t.rng.choice((0xFFFF, 0, 0x8000, t.u32(0, 0xFFFF)))
    n = t.rng.choice((0, 1, 4, 8, 12))
    return [kind, pos, base, mask, t.f(-2.0, 2.0), t.f(-2.0, 2.0), t.f(-2.0, 2.0), t.f(-2.0, 2.0), n]
