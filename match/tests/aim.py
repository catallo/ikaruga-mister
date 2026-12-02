"""tests for match/src/aim.c (tools/difftest.py; match/GUIDE.md says how they are written)"""
import struct

SHIPS_Q = 0x8C1E7E88
MODE = 0x8C174E4C              # DAT_8c174e4c: the players' mode (match/src/aim.c)
SIGS = {}
UNREACHED = {
    'aim_angle': "a which above 2 (8C094562, 8C094564) is never passed: every caller gives 0 to 2 (the mode's ship is 2), "
                 "and the game then reads the which itself as the ship's pointer, a bad address",
}
_SEQ = [0]                       # the calls so far: the (which, mode) pairs run in turn, so each pair is run


def _ship(t):
    """a ship's work (0x140 bytes, its place at +0x60, +0x64 in floats); its address"""
    b = bytearray(0x140)
    struct.pack_into('<2f', b, 0x60, t.rng.uniform(-30, 30), t.rng.uniform(-40, 40))
    return t.bytes(bytes(b))


def _ships(t):
    """the two ships (ships_q) and the mode: the two ship addresses"""
    a, b = _ship(t), _ship(t)
    if t.u32(0, 5) == 0:
        b = a                                       # both at one place: equal distances
    t.poke32(SHIPS_Q, a)
    t.poke32(SHIPS_Q + 4, b)
    t.poke8(MODE, t.rng.choice((0, 1, 2, 3, 3, 0)))
    return a, b


def _place(t, pos):
    """a place for pos (random)"""
    return t.floats(2, -30.0, 30.0)


def _pair():
    """(which, mode) in turn over 12 pairs: which 0-2, mode 0-3"""
    k = _SEQ[0] % 12
    _SEQ[0] += 1
    return k % 3, k // 3


def aim_is_second_nearer(t):
    _ships(t)
    t.ret = 'r0'
    return [_place(t, None)]


def aim_nearest_ship(t):
    _ships(t)
    t.ret = 'r0'
    return [_place(t, None)]


def aim_player_index(t):
    _ships(t)
    t.ret = 'r0'
    return [_place(t, None)]


def aim_angle(t):
    _ships(t)
    which, mode = _pair()
    t.poke8(MODE, mode)
    t.ret = 'r0'
    return [which, _place(t, None)]


def aim_turn(t):
    t.ret = 'r0'
    cur = t.u32(0, 0xFFFF)
    step = t.u32(0, 0x400)
    target = t.u32(0, 0xFFFF)
    if t.u32(0, 2) == 0:
        target = (cur + step + t.u32(0, 3)) & 0xFFFF   # just past the step: moves
    return [t.u32(0, 0xFFFF), cur, step, target]


def aim_turn_to(t):
    _ships(t)
    which, mode = _pair()
    t.poke8(MODE, mode)
    t.ret = 'r0'
    return [which, _place(t, None), t.u32(0, 0xFFFF), t.u32(0, 0x400)]


def aim_lerp(t):
    t.ret = 'fr0'
    out = t.buf(12)
    a = t.floats(3, -30.0, 30.0)
    b = t.floats(3, -30.0, 30.0)
    return [out, a, b, t.u32(0, 0xFFFF)]


def aim_beyond(t):
    _ships(t)
    t.ret = 'r0'
    return [t.f(0.0, 400.0), _place(t, None)]
