"""tests for match/src/ship_aim.c (tools/difftest.py; match/GUIDE.md says how they are written). The ships are two
player works (their place at +0x60, +0x64 and +0x68 as floats) made here and poked into ships_q; play_mode (a byte) takes
each of 0, 1, 2 and 3. atan2f runs as the game's."""
import struct

from common import ARENA

SIGS = {}
PLAY_MODE = 0x8C174E4C
SHIPS = 0x8C1E7E88              # ships_q[0] and [1]: 4-byte pointers


def _ship(t):
    b = bytearray(t.rng.getrandbits(8) for _ in range(0x80))
    struct.pack_into('<3f', b, 0x60, t.rng.uniform(-30, 30), t.rng.uniform(-40, 40), t.rng.uniform(-50, 50))
    return t.bytes(bytes(b))


def aim_at_players(t):
    t.ret = 'r0'
    t.poke8(PLAY_MODE, t.rng.choice((0, 1, 2, 3)))
    t.poke32(SHIPS, _ship(t))
    t.poke32(SHIPS + 4, _ship(t))
    return [t.floats(2, -30, 30)]
