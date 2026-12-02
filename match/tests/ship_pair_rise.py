"""tests for match/src/ship_pair_rise.c (tools/difftest.py; match/GUIDE.md says how they are written). The rise's work is
built here (0x15C bytes with its header); the two ships are Player blobs (0x134 bytes, as ship_pair's test has them).
The wings' place (wing_alt_place_all, 8C0B63CC) is replaced by a recorder that returns 0 or 1 (both places of the
rise are reached), the charge waves (8C089AC4) and the player input clearing (8C08705C) are recorders too; ship_pair_follow
and task_end run."""
import struct

from model import _Calls

SHIPS = 0x8C1E7E88                       # the two ships' Player pointers (ships_q)
PLACE_ALL, CHARGE_CREATE, PLAYER_CLEAR = 0x8C0B63CC, 0x8C089AC4, 0x8C08705C
SIGS = {}
# the switch on the state (a signed byte, as the game's char): its negative test (8C0B76A6, 76A8) is never reached,
# since the state is compared as unsigned (cmp/hi) before it, and a negative state takes the default: 0xFF is tested
UNREACHED = {'ship_pair_rise': 'the signed state is tested for negative only after the unsigned test: never negative there'}
_CALLS = {}


def _next(name):
    """which of the 25 calls of this routine's test this is (so each case runs at least once, whatever the random
    numbers): counted per routine, as the three tests of this file each run 25 times"""
    _CALLS[name] = _CALLS.get(name, 0) + 1
    return _CALLS[name] % 25


def _ship(t, colour=None, speed=None, heading=None, x=None):
    """a ship's Player (0x134 bytes): flags, colour, move speed, place, angles and heading set; header before it"""
    f = t.rng.uniform
    b = bytearray(t.rng.getrandbits(8) for _ in range(0x134))
    b[0] = t.rng.choice((0, 0x04, 0x01, 0x21, 0x0F, 0x2C, 0x24, 0x3A))
    b[6] = colour if colour is not None else t.u32(0, 1)
    struct.pack_into('<f', b, 0x3C, speed if speed is not None else t.rng.choice((0.0, 0.01, 0.5, 1.0, -0.5)))
    struct.pack_into('<3f', b, 0x60, x if x is not None else f(-30, 30), f(-40, 40), f(-2, 2))
    struct.pack_into('<3i', b, 0x84, t.rng.randint(-0x8000, 0x8000), t.rng.randint(-0x8000, 0x8000),
                     heading if heading is not None else t.rng.randint(-0x8000, 0x8000))
    t.bytes(bytes(0x18))
    return t.bytes(bytes(b))


def _ships(t, x=None):
    """the two ships, in the ships table (their places' x given, or random)"""
    for p in range(2):
        t.poke32(SHIPS + 4 * p, _ship(t, x=x))


def _pair(t, sides, frame, state):
    """the rise's work (0x15C bytes, its header before it): the state, the sides, the frame, the places, angles, start,
    goal, velocities, steps and time; the rest (the waves, flares, matrices) random"""
    f = t.rng.uniform
    b = bytearray(t.rng.getrandbits(8) for _ in range(0x15C))
    b[0] = state
    b[1] = sides[0] & 0xFF
    b[2] = sides[1] & 0xFF
    struct.pack_into('<h', b, 6, frame)
    struct.pack_into('<6f', b, 8, *[f(-30, 30) for _ in range(6)])
    struct.pack_into('<6i', b, 0x20, *[t.rng.randint(-0x8000, 0x8000) for _ in range(6)])
    struct.pack_into('<i', b, 0x38, t.rng.randint(0, 0xC0))
    struct.pack_into('<6f', b, 0x3C, *[f(-30, 30) for _ in range(6)])
    struct.pack_into('<6f', b, 0x54, *[f(-30, 30) for _ in range(6)])
    struct.pack_into('<6i', b, 0x6C, *[t.rng.randint(-0x8000, 0x8000) for _ in range(6)])
    struct.pack_into('<6i', b, 0x84, *[t.rng.randint(-0x8000, 0x8000) for _ in range(6)])
    struct.pack_into('<i', b, 0x9C, t.rng.randint(0, 0x200))
    struct.pack_into('<2i', b, 0xA0, t.rng.choice((0x60, -0x60, 0x100, -0x40)), t.rng.choice((0x60, -0x60, 0x80)))
    t.bytes(bytes(0x18))
    return t.bytes(bytes(b))


def _sides(n):
    """the sides for call n: every pair of colours or off (-1) over the 9 combinations"""
    return ((-1, 0, 1)[n % 3], (-1, 0, 1)[(n // 3) % 3])


def ship_pair_rise(t):
    n = _next('ship_pair_rise')
    c = _Calls(t)
    c.replace(PLACE_ALL, 'p', (n // 2) % 2, 1)     # both: the place not done (the rise goes on) and done
    c.replace(CHARGE_CREATE, 'i', 0, 2)
    c.replace(PLAYER_CLEAR, 'i', 0, 3)
    _ships(t)
    state = (0, 1, 2, 3, 4, 5, 0xFF)[n % 7]   # 5 and 0xFF: past the last state (a negative one too)
    frame = (0x16, 0, 5)[n % 3] if state == 0 else (0x3C, 0x3D, 0x20, 0x3E)[n % 4] if state == 3 else t.rng.choice((0, 1, 0x16))
    w = _pair(t, _sides(n), frame, state)
    return [w]


def ship_pair_rise_start(t):
    n = _next('ship_pair_rise_start')
    _ships(t, x=(0.0, 0.0, None)[n % 3])     # x exactly 0 (the step and the velocity's sign, at the edge)
    i = n % 2
    w = _pair(t, _sides(n), 0, 0)
    return [i, w]


def ship_pair_rise_goal(t):
    n = _next('ship_pair_rise_goal')
    _ships(t)
    i = n % 2
    w = _pair(t, _sides(n), 0, 0)
    return [i, w]
