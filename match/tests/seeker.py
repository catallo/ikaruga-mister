"""tests for match/src/seeker.c (tools/difftest.py; match/GUIDE.md says how they are written)"""
import math
import struct

from model import _Calls

SHIPS, CAM = 0x8C1E7E88, 0x8C1E7E90
G_FRAME_RUN, STAGE_FLAGS, PLAYERS_IN = 0x8C174E04, 0x8C1E7D50, 0x8C174E4C
POWER_ADD, POLAR_POINT, PLAYER_HIT_SET = 0x8C082D78, 0x8C0796E0, 0x8C0884A8
HALO_CREATE, PUFF_CREATE, HIT_LIST_ADD = 0x8C091858, 0x8C091978, 0x8C08A5E4

SIGS = {
    'task_create': 'ppii>p', 'task_end': 'p', 'rand16': '>i', 'njPushMatrixEx': '', 'njPopMatrixEx': '',
    'njTranslate': 'pfff', 'sprite_draw_here_z': 'fiib8i', 'sprite_draw_here': 'iib8i', 'hit_list_add': 'ib64',
}


def _ships(t):
    """the two ships (0x80 bytes each, the floats at 0x60 to 0x68 as places), and the ships' table"""
    for i in range(2):
        t.poke32(SHIPS + 4 * i, t.bytes(struct.pack('<32f', *[t.rng.uniform(-30, 30) for _ in range(32)])))


def _work(t, fields):
    """a seeker's work (0xA0 bytes) with its task header before it; fields: (offset, format, values)"""
    addr = t.bytes(bytes(0x18))
    b = bytearray(0xA0)
    for off, fmt, vals in fields:
        struct.pack_into(fmt, b, off, *vals)
    t.bytes(bytes(b))
    return addr + 0x18


def _rec(t):
    """the effects' routines recorded (their arguments logged), polar_point giving a vector of the test's own"""
    c = _Calls(t)
    c.cell = t.words([t.buf(0x1000)])
    c.replace(POWER_ADD, 'ii', 0, 1)
    c.replace(PLAYER_HIT_SET, 'iff', 0, 2)
    c.replace(HALO_CREATE, 'ip', 0, 3, mem=((1, 3, 0, 4),))
    c.replace(PUFF_CREATE, 'iip', 0, 4, mem=((2, 3, 0, 4),))
    c.replace(POLAR_POINT, 'fip', 0, 5, put=((1, [t.rng.getrandbits(32) & 0x3FFFFFFF | 0x3E000000, 0x3F000000, 0]),))


_calls = [0]


def _fields(t, state=None):
    _calls[0] += 1
    n = _calls[0]
    mode = t.u32(0, 9) if n % 4 == 0 else 9
    x, y = t.rng.uniform(-30, 30), t.rng.uniform(-40, 40)
    if mode == 0:
        x = t.rng.choice((-32.5, 32.5, -33.0, 40.0))
    if mode == 1:
        y = t.rng.choice((-42.5, 42.5, -43.0, 50.0))
    if mode == 2:
        x = t.rng.choice((-32.4, 32.4))
    if mode == 3:
        y = t.rng.choice((-42.4, 42.4))
    if state is None:
        state = (0, 1, 1, 2, 1, 0, 1, 1, 2, 1, 3, 0)[n % 12]
    lo, hi = t.rng.choice((0.625, 0.5, 0.9)), t.rng.choice((0.925, 0.7, 1.2))
    ang = t.rng.choice((0, 0x4000, -0x4000, 0x8000, t.rng.randint(-0x20000, 0x20000)))
    sx, sy = t.rng.uniform(-30, 30), t.rng.uniform(-40, 40)
    if n % 3 != 1:                                  # heading about at the ship (within 0x400 of it, or just over)
        ang = int(math.atan2(-(sx - x), sy - y) * 10430.381) + t.rng.choice((0, 100, -300, 0x3F0, 0x420, -0x500))
    return [
        (1, 'B', (state,)),
        (2, 'B', (t.rng.choice((0, 100, 0xF5, 0xF9, 0xFA, 0xFB, 0xFF)),)),
        (3, 'B', (t.rng.choice((0xFF, 0x21, 0x20, 0x40, 0x10, 0, 0xA0)),)),
        (4, 'B', (t.u32(0, 1),)),
        (8, '<3f', (x, y, t.rng.uniform(-2, 2))),
        (0x14, '<2f', (t.rng.choice((0.79, 0.8, 0.81, 1.25, 0.5, 1.5)), t.rng.uniform(0.5, 1.5))),
        (0x28, '<i', (ang,)),
        (0x2C, '<f', ((lo - 0.1, lo, lo + 0.04, hi + 0.01, hi, hi - 0.001, lo + 0.01, lo + 0.3, hi + 0.02, lo - 0.001)[n * 3 % 10],)),
        (0x3C, '<i', (t.rng.choice((0, 0x100, 0x3F0, 0x400, 0x3FF, 0x3E0, t.rng.randint(0, 0x500))),)),
        (0x40, '<i', (t.rng.choice((0x400, 0x300, 0x100, 0, 0x7000)),)),
        (0x44, '<f', (lo,)),
        (0x48, '<f', (hi,)),
        (0x4C, '<3f', (sx, sy, t.rng.uniform(-2, 2))),
        (0x5A, 'B', (t.u32(0, 3),)),
        (0x5B, 'B', (t.rng.choice((0, 0, 1, 8, 9, 0x10, 0xFF)),)),
        (0x60, '<H', (t.rng.choice((0, 0, 1, 5)),)),
        (0x9C, '<H', (t.rng.choice((0, 10, 74, 75, 76, 200)),)),
    ]


def seeker_update(t):
    _ships(t)
    _rec(t)
    t.poke32(G_FRAME_RUN, t.rng.getrandbits(32))
    t.poke8(STAGE_FLAGS, t.rng.choice((0, 0, 0, 2, 3, 1)))
    t.ret = None
    return [_work(t, _fields(t))]


def seeker_draw(t):
    cam = t.bytes(bytes(0x20))
    t.poke32(cam + 8, t.rng.randint(-500, 500) & 0xFFFFFFFF)
    t.poke32(CAM, cam)
    t.shallow = True
    t.ret = None
    f = _fields(t)
    f.append((0x98, '<I', (t.rng.choice((0x10900, 0x10900, 0x10604, 0x10605, t.u32(0, 0x7FFFF))),)))
    f.append((0x24, '<i', (t.rng.randint(-0x8000, 0x8000),)))
    f.append((0x1C, '<2f', (t.rng.uniform(0.5, 2), t.rng.uniform(0.5, 2))))
    return [_work(t, f)]


def seeker_create(t):
    _ships(t)
    t.poke8(PLAYERS_IN, t.rng.choice((0, 1, 2, 3)))
    t.ret = None
    return [t.f(0.3, 1.0), t.f(0.5, 1.5), t.f(0.3, 2.0), t.u32(0, 1) * t.u32(0, 255), t.floats(3, -30.0, 30.0),
            t.rng.choice((0x400, 0x100, t.u32(0, 0x800))), t.rng.randint(-0x20000, 0x20000)]


def seeker_create_a(t):
    _ships(t)
    t.poke8(PLAYERS_IN, t.rng.choice((0, 1, 2, 3)))
    t.ret = None
    return [t.f(0.3, 2.0), t.u32(0, 1) * t.u32(0, 255), t.floats(3, -30.0, 30.0), t.rng.randint(-0x20000, 0x20000)]
