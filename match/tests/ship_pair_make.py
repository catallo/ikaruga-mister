"""tests for match/src/ship_pair_make.c (tools/difftest.py; match/GUIDE.md says how they are written). The task is made by
task_create, which is a recorder here: it returns a junk buffer (the work, which the routine then writes) or 0 (no task,
its "if" not taken), and notes its arguments. The ships are Player blobs as ship_pair_rise's test has them."""
import struct

from model import _Calls

SHIPS = 0x8C1E7E88
PLAY_MODE, SCORES, PLAYER_DIR = 0x8C174E4C, 0x8C1E7D8C, 0x8C1E7E84
TASK_CREATE, FLAGS_D50 = 0x8C079314, 0x8C1E7D50
SIGS = {}
_CALLS = {}


def _next(name):
    """which of the 25 calls of this routine's test this is (so each case runs at least once, whatever the random
    numbers): counted per routine, as the three tests of this file each run 25 times"""
    _CALLS[name] = _CALLS.get(name, 0) + 1
    return _CALLS[name] % 25


def _ship(t):
    """a ship's Player (0x134 bytes) with its header before it"""
    b = bytearray(t.rng.getrandbits(8) for _ in range(0x134))
    t.bytes(bytes(0x18))
    return t.bytes(bytes(b))


def _start(t, n):
    """the play mode, the scores, the stage flags and the ships' pointers for call n"""
    mode = (3, 3, 0, 1, 2, 5, 6, 3, 4)[n % 9]
    t.poke8(PLAY_MODE, mode)
    t.poke32(SCORES, t.rng.randint(0, 0xFFFF))
    t.poke32(SCORES + 4, t.rng.randint(0, 0xFFFF) if n % 2 else 0x10)
    t.poke8(FLAGS_D50, t.rng.getrandbits(8))
    for p in range(2):
        t.poke32(SHIPS + 4 * p, _ship(t))
    for k in range(4):
        t.poke8(PLAYER_DIR + k, t.rng.getrandbits(8))


def _task(t, n, tag):
    """task_create's recorder: its work (a junk buffer) or no task (0, on a few calls)"""
    c = _Calls(t)
    buf = t.buf(0x400)
    c.replace(TASK_CREATE, 'ppii', 0 if n % 5 == 4 else buf, tag)
    return c


def ship_pair_create(t):
    n = _next('ship_pair_create')
    _start(t, n)
    _task(t, n, 1)
    return []


def ship_pair_rise_create(t):
    n = _next('ship_pair_rise_create')
    _start(t, n)
    _task(t, n, 2)
    return []
