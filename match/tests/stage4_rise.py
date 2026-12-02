"""tests for match/src/stage4_rise.c (tools/difftest.py; match/GUIDE.md says how they are written). The rise's work (0x150
bytes, its task header before it) is built here: its state and counter (chosen so each state and each side of its tests
runs), each ship on or off. The ships are two work buffers the game's ships_q points to (poked). The place helpers, the
sweep test, the charge waves, the input clear and the task end are shallow: each is noted with its arguments (SIGS) and
gets a made-up result (the sweep test 0 to 3, so both ways run). make's task_create is a recorder (_Calls), 0 on k % 5 == 4."""
import struct

from model import _Calls

TASK_CREATE = 0x8C079314
TASK_END = 0x8C079474
SHIPS_Q = 0x8C1E7E88
PLAY_MODE = 0x8C174E4C
PLAY_PLAYERS = 0x8C174E50
STAGE_FLAG = 0x8C1E7D50
DIR_Q = 0x8C1E7E84
STAGE = 0x8C1E7D24          # stage_state_q: +0x68 and +0x6C are the two values the start compares
SIGS = {
    'FUN_8c0c1884': 'ip', 'FUN_8c0c0f08': 'ip', 'FUN_8c0c1a24': 'ip', 'FUN_8c0c0b04': 'p>i',
    'charge_create': 'i', 'player_clear_input': 'i', 'task_end': 'p',
}
_CALLS = [0]


def _next():
    """which of the 25 calls this is (0 to 24, in order)"""
    _CALLS[0] += 1
    return (_CALLS[0] - 1) % 25


def _ships(t):
    """the two ships' work buffers, poked into ships_q"""
    for k in range(2):
        t.poke32(SHIPS_Q + 4 * k, t.buf(0x100))


def stage4_rise_make(t):
    """play_mode 0 to 3 by k; the stage values poked (both orders); the flags, direction bytes and stage flag junk"""
    t.ret = None
    k = _next()
    arm = t.buf(0x18 + 0x150)
    _Calls(t).replace(TASK_CREATE, 'ppii>p', ret=0 if k % 5 == 4 else arm + 0x18)
    _ships(t)
    t.poke8(PLAY_MODE, (3, 0, 1, 2, 3)[k % 5])
    lo, hi = t.rng.randint(0, 0x7FFFFFFF), t.rng.randint(0x80000000, 0xFFFFFFFF)
    t.poke32(STAGE + 0x68, lo if k % 2 else hi)
    t.poke32(STAGE + 0x6C, hi if k % 2 else lo)
    t.poke8(PLAY_PLAYERS, t.rng.randint(0, 255))
    t.poke8(STAGE_FLAG, t.rng.randint(0, 255))
    for k2 in range(4):
        t.poke8(DIR_Q + k2, t.rng.randint(0, 255))
    return []


def stage4_rise(t):
    """the state k % 5 (state 0 waits for 0x16 on k % 3 != 1; state 3 ends past 0x3C on half of its calls); the ships on or off"""
    t.shallow = True
    t.ret = None
    k = _next()
    st = k % 5                      # 4: a state past 3 (nothing done)
    if st == 0:
        counter = 0x16 if k % 3 != 1 else 5
    elif st == 3:
        counter = 0x3C if (k // 5) % 2 == 0 else 0x3D + k % 7
    else:
        counter = k % 5
    w = bytearray(t.rng.getrandbits(8) for _ in range(0x150))
    w[0] = st
    w[1] = t.rng.choice((0xFF, 0))
    w[2] = t.rng.choice((0xFF, 0))
    struct.pack_into('<H', w, 4, counter)
    for i in range(0x138, 0x150, 4):
        struct.pack_into('<i', w, i, t.rng.randint(-0x8000, 0x8000))
    _ships(t)
    return [t.bytes(bytes(w))]
