"""tests for match/src/hold_draw.c (tools/difftest.py; match/GUIDE.md says how they are written). The work is the
holding task's (0x290 bytes, its header before it); the ships are made here and poked into ships_q; the stage's
view is poked into stage_state_q. hold_glow and hold_side_draw are shallow (the sprites and the model are noted,
not run); hold_sides_draw notes its two calls."""
import struct

SIGS = {'njPushMatrixEx': '', 'njPopMatrixEx': '', 'njTranslateEx': 'p', 'njRotateX': 'ii', 'njRotateY': 'ii',
        'njRotateZ': 'ii', 'njTranslate': 'ifff', 'njGetMatrix': 'p', 'player_model_draw': 'p',
        'FUN_8c086b5c': 'p', 'sprite_draw_here_z': 'fiib8i', 'rand_f': '>f',
        'hold_glow': 'iip', 'FUN_8c0cf2c4': 'iip', 'hold_side_draw': 'ip', 'FUN_8c0cf3e4': 'ip'}
SHIPS_Q = 0x8C1E7E88            # ships_q: the two ships' work, by player (4-byte pointers)
STAGE = 0x8C1E7D24              # stage_state_q: its path (pos at +0x154, angles at +0x144, extra at +0x150)
_CALLS = {}


def _next(name):
    """which of the 25 calls of this routine's test this is (so each case runs at least once)"""
    _CALLS[name] = _CALLS.get(name, 0) + 1
    return _CALLS[name] % 25


def _work(t, n):
    """the holding task's work: the sides, flags, scale, glow, angles and places; the header before it"""
    r = t.rng
    b = bytearray(r.getrandbits(8) for _ in range(0x290))
    for k in range(2):
        m = (n >> 1) + k
        b[1 + k] = (-1 if m % 4 == 0 else m % 2) & 0xFF      # held or not, colour 0 or 1
        b[0x154 + k] = 1 if (n // 4) % 2 and k == 1 else 0
        struct.pack_into('<3f', b, 0x08 + 12 * k, r.uniform(-50, 50), r.uniform(-50, 50), r.uniform(-50, 50))
        struct.pack_into('<3i', b, 0x20 + 12 * k, *(r.getrandbits(16) for _ in range(3)))
    b[0x152] = 0 if (n // 8) % 2 else r.choice((1, 0x40, 0xFF))
    struct.pack_into('<f', b, 0x158, r.uniform(0.5, 3.0))
    struct.pack_into('<f', b, 0x164, 0.0 if (n // 16) % 2 else r.uniform(0.1, 2.0))
    for k in range(2):
        for j in range(2):
            struct.pack_into('<i', b, 0x168 + 8 * k + 4 * j, r.getrandbits(16))
    return t.bytes(bytes(0x18) + bytes(b)) + 0x18


def _ship(t, n, k):
    """a ship's work (0x134 bytes): state 0 to 4, flags with the hidden bit by the call, mode with bit 0x10 by the call"""
    r = t.rng
    p = bytearray(r.getrandbits(8) for _ in range(0x140))
    p[3] = (n + k) % 5
    p[0] = (p[0] | 4) if (n // 2 + k) % 2 else (p[0] & ~4)
    p[0x9E] = (p[0x9E] | 0x10) if (n // 4 + k) % 2 else (p[0x9E] & ~0x10)
    return t.bytes(bytes(p))


def hold_glow(t):
    """a side's glow: the flag byte at +0x152 nonzero or zero, +0x164 zero or not, the ship's mode bit"""
    t.shallow = True
    t.ret = None
    n = _next('hold_glow')
    k = n % 2
    j = (n // 2) % 2
    w = _work(t, n)
    for side in range(2):
        t.poke32(SHIPS_Q + 4 * side, _ship(t, n, side))
    return [k, j, w]


def hold_side_draw(t):
    """a side: held or not, its byte +0x154 set or not, its ship's state (0 to 4) and hidden bit"""
    t.shallow = True
    t.ret = None
    n = _next('hold_side_draw')
    k = n % 2
    w = _work(t, n)
    for side in range(2):
        t.poke32(SHIPS_Q + 4 * side, _ship(t, n, side))
    for i, off in enumerate((0x144, 0x148, 0x14C)):
        t.poke32(STAGE + off, t.rng.getrandbits(16))
    t.poke32(STAGE + 0x150, t.rng.getrandbits(16))
    for i in range(3):
        t.pokef(STAGE + 0x154 + 4 * i, t.rng.uniform(-100, 100))
    return [k, w]


def hold_sides_draw(t):
    """the task's draw: its two sides, each noted"""
    t.shallow = True
    t.ret = None
    n = _next('hold_sides_draw')
    return [_work(t, n)]
