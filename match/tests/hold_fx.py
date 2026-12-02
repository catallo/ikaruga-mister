"""tests for match/src/hold_fx.c (tools/difftest.py; match/GUIDE.md says how they are written). The holding task's work
(0x290 bytes, the header before it); the ships are poked into ships_q. The spins and the wave are shallow: their
arguments are noted (the wave's spec is noted by its 52 bytes, the spin's owner and stop byte by pointer)."""
import struct

from model import _Calls

SIGS = {'rand16': '>i', 'spin_create': 'ifffpppii', 'FUN_8c08d804': 'ifffpppii'}
SHIPS_Q = 0x8C1E7E88
WAVE_CREATE = 0x8C08CAA0
# the wave's spec, read from where its argument points: its place (the pointer), its radii, v and sprite, and the bytes
# its flags, step, alpha and duration (not its unk bytes at +0x2D and +0x31, nor the pointers to the frame's scale,
# factor and rot, which are the frame's own: their values are the same for every call)
SPEC_MEM = ((0, 1, 0, 4), (0, 6, 0x10, 4), (0, 1, 0x28, 4), (0, 1, 0x2C, 1, 'b'), (0, 2, 0x2E, 1, 'b'),
            (0, 1, 0x30, 1, 'b'), (0, 2, 0x32, 1, 'b'))
_CALLS = {}


def _next(name):
    """which of the 25 calls of this routine's test this is (so each case runs at least once)"""
    _CALLS[name] = _CALLS.get(name, 0) + 1
    return _CALLS[name] % 25


def _work(t, n):
    r = t.rng
    b = bytearray(r.getrandbits(8) for _ in range(0x290))
    struct.pack_into('<f', b, 0x15C, r.uniform(-4, 4))
    struct.pack_into('<f', b, 0x160, r.uniform(0, 0.01))
    return t.bytes(bytes(0x18) + bytes(b)) + 0x18


def _ship(t, n, k):
    """a ship's work: its side byte (+6) set or not by the call"""
    p = bytearray(t.rng.getrandbits(8) for _ in range(0x140))
    p[6] = 1 if (n // 2 + k) % 2 else 0
    return t.bytes(bytes(p))


def hold_spin_make(t):
    """side k's two spins: the ship's side byte set or not"""
    t.shallow = True
    t.ret = None
    n = _next('hold_spin_make')
    for side in range(2):
        t.poke32(SHIPS_Q + 4 * side, _ship(t, n, side))
    return [_work(t, n), n % 2]


def hold_burst_wave(t):
    """side k's burst wave: the ship's side byte set or not; wave_create runs (deep), so the Wave it makes is compared"""
    n = _next('hold_burst_wave')
    for side in range(2):
        t.poke32(SHIPS_Q + 4 * side, _ship(t, n, side))
    return [_work(t, n), n % 2]
