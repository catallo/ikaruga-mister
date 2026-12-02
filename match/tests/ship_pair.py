"""tests for match/src/ship_pair.c (tools/difftest.py; match/GUIDE.md says how they are written). The pair's work is
built here (0x15C bytes with its header); the two ships are Player blobs (0x134 bytes, as wing_pair's test has them).
ship_pair_frame's flares, waves and task_end are shallow: their calls are noted with their arguments. ship_pair_point's
matrix calls are shallow too (its point is compared as the bytes given to njCalcPointEx)."""
import random
import struct

SHIPS = 0x8C1E7E88                       # the two ships' Player pointers (ships_q)
PATH_ANG, PATH_EXTRA, PATH_POS = 0x8C1E7E68, 0x8C1E7E74, 0x8C1E7E78
SIGS = {
    'flare_create': 'fppih>p', 'task_end': 'p', 'snd_midi_play': 'pi>i', 'FUN_8c0b63fc': 'ib12b12>p',
    'FUN_8c0b64b4': 'ib12b12', 'njPushMatrixEx': '', 'njPopMatrixEx': '', 'njTranslateEx': 'p',
    'njRotateX': 'pi', 'njRotateY': 'pi', 'njRotateZ': 'pi', 'njTranslate': 'pfff', 'njCalcPointEx': 'b12p',
}
_CALLS = [0]


def _next():
    """which of the 25 calls this is (so each case runs at least once, whatever the random numbers)"""
    _CALLS[0] += 1
    return _CALLS[0] % 25


def _ship(t, speed=None, colour=None):
    """a ship's Player (0x134 bytes): flags, colour, move speed, place, angles and heading set; header before it"""
    f = t.rng.uniform
    b = bytearray(t.rng.getrandbits(8) for _ in range(0x134))
    b[0] = t.rng.choice((0, 0x04, 0x01, 0x21, 0x0F, 0x2C, 0x24))
    b[6] = colour if colour is not None else t.u32(0, 1)
    struct.pack_into('<f', b, 0x3C, speed if speed is not None else t.rng.choice((0.0, 0.01, 0.025, 0.03, 0.5, 1.0, -0.5)))
    struct.pack_into('<3f', b, 0x60, f(-30, 30), f(-40, 40), f(-2, 2))
    struct.pack_into('<3i', b, 0x84, t.rng.randint(-0x8000, 0x8000), t.rng.randint(-0x8000, 0x8000),
                     t.rng.randint(-0x8000, 0x8000))
    t.bytes(bytes(0x18))
    return t.bytes(bytes(b))


def _ships(t, speeds=(None, None), colours=(None, None)):
    """the two ships, in the ships table, and the stage's path (its angles and place)"""
    for p in range(2):
        t.poke32(SHIPS + 4 * p, _ship(t, speeds[p], colours[p]))
    for a in (PATH_ANG, PATH_ANG + 4, PATH_ANG + 8):
        t.poke32(a, t.rng.randint(0, 0xFFFF))
    t.poke32(PATH_EXTRA, t.rng.randint(0, 0xFFFF))
    for k in range(3):
        t.pokef(PATH_POS + 4 * k, t.rng.uniform(-30, 30))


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


def _pair(t, sides, frame=None, state=None):
    """the pair's work (0x15C bytes, its header before it): the sides given, the frame, the flares and the wave
    (each a task's work) and the rest random"""
    f = t.rng.uniform
    b = bytearray(0x15C)
    b[0] = state if state is not None else t.u32(0, 4)
    b[1] = sides[0] & 0xFF
    b[2] = sides[1] & 0xFF
    b[3] = t.u32(0, 1)
    b[4] = t.u32(0, 1)
    struct.pack_into('<h', b, 6, frame if frame is not None else t.rng.choice((0, 1, 0x78, 0x96)))
    struct.pack_into('<6f', b, 8, *[f(-30, 30) for _ in range(6)])
    struct.pack_into('<6i', b, 0x20, *[t.rng.randint(-0x8000, 0x8000) for _ in range(6)])
    struct.pack_into('<i', b, 0x38, t.rng.randint(0, 0xC0))
    struct.pack_into('<6f', b, 0x3C, *[f(-30, 30) for _ in range(6)])
    struct.pack_into('<6f', b, 0x54, *[f(-30, 30) for _ in range(6)])
    struct.pack_into('<6i', b, 0x6C, *[t.rng.randint(-0x8000, 0x8000) for _ in range(6)])
    struct.pack_into('<6i', b, 0x84, *[t.rng.randint(-0x20000, 0x20000) for _ in range(6)])
    struct.pack_into('<i', b, 0x9C, t.rng.randint(0, 0x200))
    struct.pack_into('<6f', b, 0xA8, *[f(-30, 30) for _ in range(6)])
    struct.pack_into('<f', b, 0xC0, f(0, 0.5))
    struct.pack_into('<32f', b, 0xC4, *[f(-1, 1) for _ in range(32)])
    for k in range(2):
        struct.pack_into('<I', b, 0x144 + 4 * k, _flare(t))
        struct.pack_into('<I', b, 0x14C + 4 * k, _flare(t))
        struct.pack_into('<I', b, 0x154 + 4 * k, _work(t, 0x68))
    t.bytes(bytes(0x18))
    return t.bytes(bytes(b))


def _sides(t, n, i):
    """two sides for the pair: ship i's is off (-1) or on (colour 0 or 1) by the call's number n, the other random"""
    mine = -1 if (n >> 1) & 1 == 0 else (n >> 2) & 1
    other = t.rng.choice((-1, 0, 1))
    return (mine, other) if i == 0 else (other, mine)


def _frame_for(n, sides, i):
    """a frame for ship i by the call's number: its flares' (at 0x78 or 0x96 by colour), its charge (8 after), its
    burst (0x20 after), the frame after the flares, or a frame none of them"""
    base = 0x78 if sides[i] == 0 else 0x96
    return (base, base + 8, base + 0x20, base + 1, 0x10)[(n // 4) % 5]


def ship_pair_flares(t):
    t.shallow = True
    t.ret = None
    n = _next()
    i = n & 1
    return [i, _pair(t, _sides(t, n, i))]


def ship_pair_start(t):
    t.ret = None
    n = _next()
    i = n & 1
    _ships(t)
    return [i, _pair(t, _sides(t, n, i))]


def ship_pair_follow(t):
    t.ret = None
    n = _next()
    i = n & 1
    _ships(t)
    return [i, _pair(t, _sides(t, n, i))]


def ship_pair_return(t):
    t.ret = None
    n = _next()
    i = n & 1
    _ships(t)
    return [i, _pair(t, _sides(t, n, i))]


def ship_pair_frame(t):
    t.ret = None
    t.shallow = True
    n = _next()
    i = n & 1
    sides = _sides(t, n, i)
    c = 0 if n % 4 == 2 else 1         # the charge (on the call's ship 0 or 1) and burst are made in colour 0 and 1
    _ships(t, colours=(c, c))
    frame = _frame_for(n, sides, i)
    return [i, _pair(t, sides, frame=frame)]


def ship_pair_launch(t):
    t.ret = None
    n = _next()
    i = n & 1
    _ships(t)
    return [i, _pair(t, _sides(t, n, i))]


def ship_pair_point(t):
    t.ret = None
    t.shallow = True
    n = _next()
    i = n & 1
    _ships(t)
    return [i, _pair(t, _sides(t, n, i))]


# ---- FUN_8c0b6d64: the update ----
from model import _Calls
from common import ARENA

PLACE_ALL, CHARGE_CREATE, PLAYER_CLEAR = 0x8C0B63CC, 0x8C089AC4, 0x8C08705C
POINT, FRAME = 0x8C0B6C38, 0x8C0B69BC
TWEEN_INT, TWEEN_FLOAT, FLARE_CREATE, CAMERA = 0x8C07FF14, 0x8C080058, 0x8C08E2E0, 0x8C1E7E90
UNREACHED = {'FUN_8c0b6d64': 'the signed state is tested for negative only after the unsigned test: never negative there'}
_SIDES = [(a, b) for a in (-1, 0, 1) for b in (-1, 0, 1)]
# the calls in turn: (state, sides, frame, wings placed (what wing_alt_place_all gives), time, rate, count, burst bytes)
CASES = [(0, (0, 1), 0x16, 0, 0, 0, 0, (0, 0)), (0, (1, 0), 0x16, 1, 0, 0, 0, (0, 0)), (0, (-1, 0), 5, 0, 0, 0, 0, (0, 0)),
         (0, (0, 0), 0x15, 1, 0, 0, 0, (0, 0))]
for k, sd in enumerate(_SIDES):                      # state 1: the flares' time (0x3000 after the step) or not, placed or not
    CASES.append((1, sd, 3, k % 2, (0x3000 - 0x80, 0x100, 0x3000 - 0x7F)[k % 3], 0, 0, (0, 0)))
CASES += [(1, (0, 1), 3, 1, 0x3000 - 0x80, 0, 0, (0, 0)), (1, (1, 1), 3, 0, 0x3000 - 0x80, 0, 0, (0, 0))]
for k, sd in enumerate(_SIDES):                      # state 2: the rate and count at their limits, each burst byte, placed or not
    for v, (rate, count, burst, done) in enumerate([(0.0, 0, (0, 0), 0), (0.499, 0xBF, (1, 0), 1), (0.5, 0xC0, (0, 1), 0),
                                                    (0.6, 0xC1, (1, 1), 1)]):
        CASES.append((2, sd, (0x78, 0x96, 0x10, 0)[(k + v) % 4], done, 0x40, rate, count, burst))
for k, sd in enumerate(_SIDES):                      # state 3: each side's turn, placed or not
    CASES.append((3, sd, 3, k % 2, 0, 0, 0, (0, 0)))
CASES += [(3, (0, 1), 3, 1, 0, 0, 0, (0, 0)), (3, (1, 0), 3, 0, 0, 0, 0, (0, 0))]
for sd in _SIDES:                                    # state 4: each side on or off
    CASES.append((4, sd, 3, 0, 0, 0, 0, (0, 0)))
CASES += [(5, (0, 1), 3, 0, 0, 0, 0, (0, 0)), (0xFF, (1, 0), 3, 1, 0, 0, 0, (0, 0))]


def _index(t, name):
    """which call this is (the generator is seeded by it: tools/difftest.py), so a run stopped early does not shift the cases"""
    for s in range(256):
        if random.Random(s * 7919 + len(name)).getstate() == t.rng.getstate():
            return s
    return 0


def FUN_8c0b6d64(t):
    t.ret = None
    state, sides, frame, done, time, rate, count, burst = CASES[_index(t, 'FUN_8c0b6d64') % len(CASES)]
    c = _Calls(t)
    c.replace(PLACE_ALL, 'p', done, 1)
    c.replace(CHARGE_CREATE, 'i', 0, 2)
    c.replace(PLAYER_CLEAR, 'i', 0, 3)
    c.replace(TWEEN_INT, 'cppii', 0, 4)
    c.replace(TWEEN_FLOAT, 'fcppi', 0, 5)
    c.replace(FLARE_CREATE, 'fppih', _flare(t), 6)
    c.replace(POINT, 'ip', 0, 7)           # ship_pair_point and ship_pair_frame have their own tests (they touch the matrix\n    c.replace(FRAME, 'ip', 0, 8)           # stack and the sound driver, where a stop in both runs would hide the rest)
    _ships(t)
    t.poke32(CAMERA, t.bytes(bytes(t.rng.getrandbits(8) for _ in range(0xA8))))
    w = _pair(t, sides, frame, state)
    o = w - ARENA
    struct.pack_into('<i', t.mem, o + 0x9C, time if time else struct.unpack_from('<i', t.mem, o + 0x9C)[0])
    t.mem[o + 3], t.mem[o + 4] = burst
    if state == 2:
        struct.pack_into('<f', t.mem, o + 0xC0, rate)
        struct.pack_into('<i', t.mem, o + 0x38, count)
    return [w]


FUN_8c0b6d64.calls = len(CASES)
