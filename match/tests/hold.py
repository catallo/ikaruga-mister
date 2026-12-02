"""tests for match/src/hold.c (tools/difftest.py; match/GUIDE.md says how they are written). The holding thing's work (HoldWork,
0x290 bytes, its header before it) is built here: the sides (-1 not held, 0 or 1 by colour), the places, angles, progress.
The ships (0x134 bytes: flags0 at +0, state at +3, place at +0x60, angles at +0x84..+0x8C), the camera (its on byte at +0,
its distance at +8) and the stage's path (stage_state_q +0x144..+0x158) are poked. The matrix calls, the ship's model draw
and the flares are noted, not run (shallow). The part's step runs the game's aim_lerp; the draw and the step of both
parts are shallow, each part noted with its work."""
import struct

from model import _Calls

SHIPS, CAM, STAGE = 0x8C1E7E88, 0x8C1E7E90, 0x8C1E7D24
FLARE_CREATE = 0x8C08E2E0
SIGS = {
    'njPushMatrixEx': '', 'njPopMatrixEx': '', 'njTranslateEx': 'p', 'njTranslate': 'pfff',
    'njRotateX': 'pi', 'njRotateY': 'pi', 'njRotateZ': 'pi', 'njGetMatrix': 'p', 'player_model_draw': 'p',
    'flare_create': 'fppih>p', 'hold_part_draw': 'ip', 'hold_part_step': 'cp',
}
_CALLS = [0]


def _next():
    """which of the 25 calls this is (0 to 24, in order)"""
    _CALLS[0] += 1
    return (_CALLS[0] - 1) % 25


def _player(t, state, flags):
    """a ship's Player (0x134 bytes): its flags0, its state, its place at +0x60, its angles at +0x84..+0x8C"""
    b = bytearray(t.rng.getrandbits(8) for _ in range(0x134))
    b[0] = flags & 0xFF
    b[3] = state
    struct.pack_into('<3f', b, 0x60, *[t.rng.uniform(-60, 60) for _ in range(3)])
    struct.pack_into('<3i', b, 0x84, *[t.rng.randint(-0x8000, 0x7FFF) for _ in range(3)])
    return bytes(b)


def _ships(t, n):
    """the two ships: the state (0 to 4) and flag 4 vary with n"""
    for p in range(2):
        state = (0, 2, 3, 4, 1)[(n + p) % 5]
        flags = (t.rng.getrandbits(8) | 4) if (n + p) % 2 == 0 else (t.rng.getrandbits(8) & ~4)
        t.poke32(SHIPS + 4 * p, t.bytes(_player(t, state, flags)))


def _camera(t, on, dist):
    """the camera's work: its on byte at +0 and its distance at +8"""
    cam = bytearray(t.rng.getrandbits(8) for _ in range(0x20))
    cam[0] = on
    struct.pack_into('<i', cam, 8, dist)
    t.poke32(CAM, t.bytes(bytes(cam)))


def _stage(t):
    """the stage's path: the angles at +0x144 (3), the extra at +0x150 and the place at +0x154"""
    for i in range(3):
        t.poke32(STAGE + 0x144 + 4 * i, t.rng.randint(-0x8000, 0x7FFF) & 0xFFFFFFFF)
    t.poke32(STAGE + 0x150, t.rng.randint(-0x8000, 0x7FFF) & 0xFFFFFFFF)
    for i in range(3):
        t.pokef(STAGE + 0x154 + 4 * i, t.rng.uniform(-60, 60))


def _work(t, sides, pos=None, rot=None, start=None, goal=None, start_rot=None, goal_rot=None, progress=None):
    """the holding thing's work (0x290 bytes, the 0x18 header before it): each field given is written (per side),
    the rest is junk. sides: the two sides' colours (-1 not held)."""
    b = bytearray(t.rng.getrandbits(8) for _ in range(0x290))
    b[1] = sides[0] & 0xFF
    b[2] = sides[1] & 0xFF
    for field, vals in ((0x08, pos), (0x38, start), (0x50, goal)):
        if vals is not None:
            for i in range(2):
                struct.pack_into('<3f', b, field + 12 * i, *vals[i])
    for field, vals in ((0x20, rot), (0x68, start_rot), (0x80, goal_rot)):
        if vals is not None:
            for i in range(2):
                struct.pack_into('<3i', b, field + 12 * i, *vals[i])
    if progress is not None:
        struct.pack_into('<i', b, 0x98, progress)
    return t.bytes(bytes(0x18) + bytes(b)) + 0x18


def _pts(t, scale=60.0):
    """two places of three floats each"""
    return [tuple(t.rng.uniform(-scale, scale) for _ in range(3)) for _ in range(2)]


def _angs(t):
    """two sets of three angles (ints)"""
    return [tuple(t.rng.randint(-0x8000, 0x7FFF) for _ in range(3)) for _ in range(2)]


def _sides(n):
    """the two sides' colours: each -1, 0 or 1, by n, so every side state comes up over the calls"""
    return [(-1, 0, 1)[(n // 2) % 3], (-1, 0, 1)[(n // 6) % 3]]


# -- hold_part_draw ---------------------------------------------------------------------------------------------------
def hold_part_draw(t):
    t.shallow = True
    t.ret = None
    n = _next()
    k = n % 2
    _ships(t, n)
    _stage(t)
    _camera(t, (0, 1, 2)[(n // 3) % 3], t.rng.randint(-500, 500))
    w = _work(t, _sides(n), pos=_pts(t), rot=_angs(t))
    return [k, w]


# -- hold_part_step ---------------------------------------------------------------------------------------------------
def hold_part_step(t):
    t.ret = None
    n = _next()
    k = n % 2
    progress = (0x8000, 0x7FFF, 0x4000, 0x8001, -0x1000)[n % 5]
    w = _work(t, _sides(n), pos=_pts(t), start=_pts(t), goal=_pts(t), rot=_angs(t),
              start_rot=_angs(t), goal_rot=_angs(t), progress=progress)
    return [k, w]


# -- hold_draw --------------------------------------------------------------------------------------------------------
def hold_draw(t):
    t.shallow = True
    t.ret = None
    n = _next()
    _ships(t, n)
    _stage(t)
    _camera(t, (0, 1)[n % 2], t.rng.randint(-500, 500))
    return [_work(t, _sides(n), pos=_pts(t), rot=_angs(t))]


# -- hold_arrived -----------------------------------------------------------------------------------------------------
def hold_arrived(t):
    t.shallow = True
    t.ret = 'r0'
    progress = t.rng.choice((0, 0x7FFF, 0x8000, 0x8001, 0x4000, 0xFFFF, t.rng.randrange(0x10000)))
    w = bytearray(t.rng.getrandbits(8) for _ in range(0xA0))
    w[0x98:0x9C] = progress.to_bytes(4, 'little')
    return [t.bytes(bytes(0x18) + bytes(w)) + 0x18]


# -- hold_part_setup --------------------------------------------------------------------------------------------------
def hold_part_setup(t):
    t.ret = None
    n = _next()
    k = n % 2
    _ships(t, n)
    _Calls(t).replace(FLARE_CREATE, 'fppih>p', ret=t.buf(0x9C))
    return [k, _work(t, _sides(n))]
