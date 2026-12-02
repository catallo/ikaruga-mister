"""tests for match/src/stage3_ship_update.c (tools/difftest.py; match/GUIDE.md says how they are written). The ships' work
is 0xC bytes (two angles, two sprite counters at +8 and +0xA); the players' direction bytes (player_dir_q) are poked.
Nothing is called."""
import struct

DIR = 0x8C1E7E84                     # player_dir_q: each player's direction byte


def stage3_ship_update(t):
    t.ret = None
    k = _next()
    for i in range(4):
        t.poke8(DIR + i, t.rng.getrandbits(8) if k % 5 else 0)
    w = bytearray(t.rng.getrandbits(8) for _ in range(0xC))
    struct.pack_into('<2H', w, 8, t.rng.choice((0, 1, 5)), t.rng.choice((0, 1, 20)))
    return [t.bytes(bytes(w))]


def _next():
    """the call's number, 0 to 24 over the 25 calls"""
    _CALLS[0] += 1
    return (_CALLS[0] - 1) % 25


_CALLS = [0]
