"""tests for match/src/spread_ship.c (tools/difftest.py; match/GUIDE.md says how they are written). The spread's work
(0x150 bytes, its places and angles) is built here; the two ships (0x80 bytes, flags at +0 and state at +3) and the
camera (its int at +8) are as wheel_pellet's. The matrix calls and the ship's model draw are noted, not run (shallow)."""
import struct

from model import _Calls

SHIPS, CAM = 0x8C1E7E88, 0x8C1E7E90
FLARE_CREATE = 0x8C08E2E0
TABLE_PLACE, TABLE_ANG = 0x8C0F6CD4, 0x8C0F6CEC     # the setup's tables: 6 floats (the targets' places), 6 ints (angles)
SIGS = {
    'njPushMatrixEx': '', 'njPopMatrixEx': '', 'njTranslate': 'pfff', 'njRotateX': 'pi', 'njRotateY': 'pi',
    'njRotateZ': 'pi', 'njGetMatrix': 'p', 'player_model_draw': 'p', 'flare_create': 'fppih>p',
    'spread_ship_part_draw': 'ip', 'spread_ship_blend': 'ip',
}
_CALLS = [0]


def _next():
    """which of the 25 calls this is (0 to 24, in order)"""
    _CALLS[0] += 1
    return (_CALLS[0] - 1) % 25


def _ships(t, k):
    """the two ships (0x80 bytes: flags at +0, state at +3) and the camera's int at +8; the state and flags vary with k"""
    for i in range(2):
        b = bytearray(t.rng.getrandbits(8) for _ in range(0x80))
        b[0] = (t.rng.getrandbits(8) | 4) if (k + i) % 2 == 0 else (t.rng.getrandbits(8) & ~4)
        b[3] = (0, 1, 2, 3, 4)[(k + 2 * i) % 5]
        t.poke32(SHIPS + 4 * i, t.bytes(bytes(b)))
    cam = t.bytes(bytes(0x20))
    t.poke32(cam + 8, t.rng.randint(-500, 500) & 0xFFFFFFFF)
    t.poke32(CAM, cam)


def _work(t, on=(0, 0), time=0, pos=None, ang=None, start=None, target=None, sa=None, ta=None):
    """the spread's work (0x150 bytes): each field given is written, the rest is junk"""
    b = bytearray(t.rng.getrandbits(8) for _ in range(0x150))
    b[1] = on[0] & 0xFF
    b[2] = on[1] & 0xFF
    struct.pack_into('<i', b, 0x98, time)
    for field, vals, fmt in ((0x08, pos, '<3f'), (0x38, start, '<3f'), (0x50, target, '<3f')):
        for i in range(2):
            if vals is not None:
                struct.pack_into(fmt, b, field + 12 * i, *vals[i])
    for field, vals in ((0x20, ang), (0x68, sa), (0x80, ta)):
        for i in range(2):
            if vals is not None:
                struct.pack_into('<3i', b, field + 12 * i, *vals[i])
    return t.bytes(bytes(b))


def _pts(t, scale=400.0):
    """two places of three floats each"""
    return [tuple(t.rng.uniform(-scale, scale) for _ in range(3)) for _ in range(2)]


def _angs(t):
    """two sets of three angles (ints)"""
    return [tuple(t.rng.randint(-0x8000, 0x7FFF) for _ in range(3)) for _ in range(2)]


# -- spread_ship_part_draw -----------------------------------------------------------------------------------------
def spread_ship_part_draw(t):
    t.shallow = True
    t.ret = None
    k = _next()
    _ships(t, k)
    on = [(1, 0), (0, 1), (0, 0), (-1, 0)][k % 4]
    w = _work(t, on=on, pos=_pts(t, 60.0), ang=_angs(t))
    return [k % 2, w]


# -- spread_ship_draw ------------------------------------------------------------------------------------------------
def spread_ship_draw(t):
    t.shallow = True
    t.ret = None
    k = _next()
    _ships(t, k)
    on = [(0, 0), (-1, 0), (0, -1), (-1, -1)][k % 4]
    w = _work(t, on=on, pos=_pts(t, 60.0), ang=_angs(t))
    _Calls(t).replace(0x8C0C087C, 'ip')
    return [w]


# -- spread_ship_blend -----------------------------------------------------------------------------------------------
def spread_ship_blend(t):
    t.ret = None
    k = _next()
    _ships(t, k)
    on = [(0, 0), (-1, 0), (0, 0), (0, -1)][k % 4]
    time = t.rng.randint(0, 0x7FFF) if k % 3 else t.rng.randint(0x8000, 0x9000)
    if k % 6 == 5:
        time = 0x8000
    w = _work(t, on=on, time=time, pos=_pts(t), start=_pts(t), target=_pts(t),
              ang=_angs(t), sa=_angs(t), ta=_angs(t))
    return [k % 2, w]


# -- spread_ship_step ------------------------------------------------------------------------------------------------
def spread_ship_step(t):
    t.ret = 'r0'
    k = _next()
    _ships(t, k)
    on = [(0, 0), (-1, 0), (0, -1), (-1, -1)][k % 4]
    time = t.rng.randint(0, 0x7FFF) if k % 2 else t.rng.randint(0x8000, 0x9000)
    if k % 5 == 4:
        time = 0x7FFF
    if k % 5 == 3:
        time = 0x8000
    w = _work(t, on=on, time=time, pos=_pts(t), start=_pts(t), target=_pts(t),
              ang=_angs(t), sa=_angs(t), ta=_angs(t))
    return [w]


# -- spread_ship_setup -----------------------------------------------------------------------------------------------
def _player(t, k):
    """a ship's Player (0x134 bytes): its place at +0x60, its angles at +0x84, +0x88 and +0x8C; flags0 random"""
    b = bytearray(t.rng.getrandbits(8) for _ in range(0x134))
    struct.pack_into('<3f', b, 0x60, *[t.rng.uniform(-60, 60) for _ in range(3)])
    struct.pack_into('<3i', b, 0x84, *[t.rng.randint(-0x8000, 0x7FFF) for _ in range(3)])
    return t.bytes(bytes(b))


def spread_ship_setup(t):
    t.ret = None
    k = _next()
    for p in range(2):
        t.poke32(SHIPS + 4 * p, _player(t, p))
    on = [(-1, -1), (-1, 0), (0, -1), (1, -1), (0, 0), (1, 1), (0, 1), (1, 0)][k % 8]
    # the tables are poked (in both runs) so each entry is read as its own value: the game's own numbers would hide a wrong index
    for j in range(6):
        t.pokef(TABLE_PLACE + 4 * j, t.rng.uniform(-30, 30))
        t.poke32(TABLE_ANG + 4 * j, t.rng.randint(-0x20000, 0x20000) & 0xFFFFFFFF)
    c = _Calls(t)
    c.replace(FLARE_CREATE, 'fppih>p', ret=t.buf(0x9C))
    return [k % 2, _work(t, on=on)]
