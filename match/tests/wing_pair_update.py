"""tests for match/src/wing_pair_update.c (tools/difftest.py; match/GUIDE.md says how they are written). Shallow: the
pair's parts (apply, start, follow, frame), the shot slot's reset, the tweens, the brake, the players' calls and the
matrix calls are noted with their arguments; dual_place_all and boss2_mix give back what the test chooses and
njCalcPointEx fills in the point it is given. The 25 calls go through CASES (state, mode, frame, rate, level, speed)."""
import struct

from model import _Calls

STAGE = 0x8C1E7D24
PATH_ANG, PATH_EXTRA, PATH_POS = 0x8C1E7E68, 0x8C1E7E74, 0x8C1E7E78
SHIPS, CAM = 0x8C1E7E88, 0x8C1E7E90
DUAL_PLACE_ALL, BOSS2_MIX, CALC_POINT = 0x8C0A565C, 0x8C0A5544, 0x8C03C5E4
SIGS = {
    'wing_pair_ship_apply': 'ip', 'wing_pair_start': 'ip', 'wing_pair_follow': 'ip', 'wing_pair_frame': 'ip',
    'shot_side_reset': 'ip', 'player_clear_input': 'i', 'players_dec_26': '', 'task_end': 'p',
    'tween_int_start': 'cppii>p', 'stage_brake_create': 'ff>p', 'njPushMatrixEx': '', 'njPopMatrixEx': '',
    'njTranslateEx': 'b12', 'njTranslate': 'ifff', 'njRotateX': 'ii', 'njRotateY': 'ii', 'njRotateZ': 'ii',
}
_CALLS = [0]
UNREACHED = {'wing_pair_update': 'the switch on the mode byte tests it above 5 (unsigned), then for negative: a byte that was extended unsigned is never negative (8C0A6356/8C0A6358)'}

# (state, mode, frame, rate, level, speed)
CASES = [
    (0, 0, 0x20, 0.0, 0.5, 0.0),         # state 0: the ships are copied; frame 0x20 starts the pair
    (0, 0, 0x16, 0.0, 0.5, 0.0),         # mode 0: the camera angles tween
    (0, 0, 0x30, 0.0, 0.5, 0.0),         # nothing
    (0, 1, 5, 0.0005, 0.9999, 0.0),      # mode 1: the rate rises; the level goes past 1
    (0, 1, 5, 0.002, 0.2, 0.0),          # mode 1 over
    (1, 2, 7, 0.0006, 0.3, 0.0),         # state 1; mode 2 over (rate low): the tween
    (1, 2, 7, 0.001, 0.3, 0.0),          # mode 2: the rate falls
    (2, 4, 0x244, 0.0, 0.4, 0.0),        # state 2 over (mode over 3); mode 4: the brake
    (2, 4, 0x271, 0.0, 0.4, 0.0),        # mode 4: the camera tween, then mode 5
    (2, 4, 0x100, 0.01, 0.4, 0.0),       # mode 4 only slows the rate
    (2, 3, 0x200, 0.01, 0.5, 0.0),       # state 2 not over; mode 3 level low, frame late
    (3, 3, 0x10, 0.01, 0.9, 0.5),        # state 3 (speed up); mode 3: the tween, 8 and 0.1
    (3, 5, 0x10, 0.0, 0.5, 2.5),         # state 3 with the speed at 2; mode 5 waits
    (3, 5, 0x10, 0.0, 0.5, 1.95),        # the speed goes up
    (4, 6, 0x300, 0.0, 0.5, 1.0),        # the end
    (4, 5, 0x300, 0.0, 0.5, 1.0),        # state 4 with mode 5
    (4, 7, 0x300, 0.0, 0.5, 1.0),        # mode over 5: no level
    (3, 3, 0x20, 0.01, 0.5, 0.0),        # state 3, mode 3 level low, frame low
    (0, 2, 0x20, 0.0007, 0.5, 0.0),      # rate equal to the limit
    (1, 0, 0x16, 0.0, 0.5, 0.0),
    (0, 5, 0x20, 0.0, 0.5, 0.0),
    (3, 1, 3, 0.0, 0.5, 0.5),
    (2, 6, 0x10, 0.0, 0.5, 0.0),         # state 2, mode 6
    (1, 3, 0x160, 0.0, 0.8, 0.0),
    (3, 2, 0x10, 0.0, 0.5, 0.1),
]


def wing_pair_update(t):
    t.shallow = True
    t.ret = None
    _CALLS[0] += 1
    k = (_CALLS[0] - 1) % 25
    state, mode, frame, rate, level, speed = CASES[k % len(CASES)]
    f = t.rng.uniform
    c = _Calls(t)
    c.replace(DUAL_PLACE_ALL, 'p', t.rng.choice((0, 1)) if k % 5 else k % 2, 1)
    c.replace(BOSS2_MIX, 'f>i', t.rng.getrandbits(32), 2)
    c.replace(CALC_POINT, 'b12p', 0, 3, put=[(1, [t.rng.getrandbits(32) for _ in range(3)])])
    for p in range(2):
        b = bytearray(t.rng.getrandbits(8) for _ in range(0x134))
        b[0] = t.rng.choice((0, 0x04, 0x01, 0x21, 0x0F, 0x2C, 0x24))
        struct.pack_into('<3f', b, 0x60, f(-30, 30), f(-40, 40), f(-2, 2))
        struct.pack_into('<3i', b, 0x84 - 4, t.rng.randint(-0x8000, 0x8000), t.rng.randint(-0x8000, 0x8000),
                         t.rng.randint(-0x8000, 0x8000))
        t.poke32(SHIPS + 4 * p, t.bytes(bytes(b)))
    cam = t.bytes(bytes(t.rng.getrandbits(8) for _ in range(0x98)))
    t.poke32(CAM, cam)
    for a in (PATH_ANG, PATH_ANG + 4, PATH_ANG + 8, PATH_EXTRA):
        t.poke32(a, t.rng.randint(0, 0xFFFF))
    for i in range(3):
        t.pokef(PATH_POS + 4 * i, f(-30, 30))
    t.poke8(STAGE + 0x32, t.rng.choice((0, 0, 1)))
    b = bytearray(t.rng.getrandbits(8) for _ in range(0x15C))
    b[0], b[1] = mode, state
    struct.pack_into('<H', b, 2, frame)
    b[0x10] = t.rng.choice((0xFF, 0, 1, 0, 1))
    b[0x11] = t.rng.choice((0xFF, 0, 1, 1, 0))
    if k not in (13, 17, 18, 19):               # both sides on (the speed factor is by the side's colour)
        b[0x10], b[0x11] = (0, 1) if k % 2 == 0 else (1, 0)
    if k in (2, 13, 18):
        b[0x10] = 0xFF                          # the first side off
    if k in (3, 17, 19):
        b[0x11] = 0xFF                          # the second side off
    struct.pack_into('<2f', b, 8, level, rate)
    struct.pack_into('<f', b, 0xA8, speed)
    t.bytes(bytes(0x18))
    return [t.bytes(bytes(b))]
