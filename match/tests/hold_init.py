"""tests for match/src/hold_init.c (tools/difftest.py; match/GUIDE.md says how they are written). The holding task's
work (0x290 bytes, the header before it) with its sides; each side's ship is made here and poked into ships_q. The
routine calls nothing: it is deep. The tables it reads are the file's own (hold2_goal_tab, hold2_goal_rot_tab)."""
import struct

SIGS = {}
SHIPS_Q = 0x8C1E7E88
_CALLS = {}


def _next(name):
    """which of the 25 calls of this routine's test this is (so each case runs at least once)"""
    _CALLS[name] = _CALLS.get(name, 0) + 1
    return _CALLS[name] % 25


def _work(t, n):
    r = t.rng
    b = bytearray(r.getrandbits(8) for _ in range(0x290))
    for k in range(2):
        side = -1 if ((n >> 1) + k) % 4 == 0 else ((n >> 1) + k) % 2
        b[1 + k] = side & 0xFF                          # held or not, colour 0 or 1
        struct.pack_into('<3f', b, 0x08 + 12 * k, r.uniform(-50, 50), r.uniform(-50, 50), r.uniform(-50, 50))
    return t.bytes(bytes(0x18) + bytes(b)) + 0x18


def _ship(t):
    """a ship's work (0x134 bytes): its place, its angles and its flags random"""
    p = bytearray(t.rng.getrandbits(8) for _ in range(0x140))
    struct.pack_into('<3f', p, 0x60, *(t.rng.uniform(-100, 100) for _ in range(3)))
    return t.bytes(bytes(p))


def hold_side_init(t):
    """side k: held or not (by the call), its colour 0 or 1, its ship's flags"""
    n = _next('hold_side_init')
    k = n % 2
    w = _work(t, n)
    for side in range(2):
        t.poke32(SHIPS_Q + 4 * side, _ship(t))
    return [k, w]
