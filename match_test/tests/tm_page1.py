"""tests for match_test/src/tm_page1.c (tools/difftest.py with IKA_PROG=test; match/GUIDE.md says how they are written).
Both pages run deep: the text drawer tm_text_printf runs (its vsprintf included), and what it draws is compared through
the recorder on tm_text_draw (the string's 32 bytes and the position); tm_backup_wait is a recorder. The page state, the
pads and the two input lines are given as random values, so every branch goes both ways."""
import struct
from model import _Calls
from common import ARENA

TEXT_DRAW = 0x8C04F294          # tm_text_draw: flags, the string (32 bytes compared), the position (12 bytes), flag2
BACKUP_WAIT = 0x8C04F62C        # tm_backup_wait: waits for the hardware (a recorder here)
PADS = 0x8C0BA6E0               # the pointers to the two pads' work (TmPad, held at +8)
FLAGS_A = 0x8C0BA6E8            # input line 2 (SERVICE): byte 0 the state, byte 2 the pressed edge
FLAGS_B = 0x8C0BA6EC            # input line 1 (TEST): byte 0 the state, byte 2 the pressed edge

UNREACHED = {}


def _junk_or_zero(t):
    """a byte that is zero half the time (so both paths run), else junk"""
    return 0 if t.rng.random() < 0.5 else t.rng.randrange(1, 256)


def _state(t):
    """the page state (8 bytes, junk): its cursor (+2) a number 0 to 4, as the menu leaves it"""
    st = t.buf(8)
    struct.pack_into('<h', t.mem, st - ARENA + 2, t.rng.randrange(5))
    return st


def _setup(t):
    """the pads (junk held bits) and the two input lines' bytes"""
    for p in range(2):
        t.poke32(PADS + 4 * p, t.buf(0x34))
    for a in range(4):
        t.poke8(FLAGS_A + a, _junk_or_zero(t))
        t.poke8(FLAGS_B + a, _junk_or_zero(t))


def _text(t):
    """tm_text_printf runs; tm_text_draw is noted (its string's 32 bytes and its position)"""
    c = _Calls(t)
    c.replace(TEXT_DRAW, 'ib32b12i')
    return c


def tm_game_test_menu(t):
    _text(t)
    _Calls(t).replace(BACKUP_WAIT, '', ret=t.rng.randrange(2))
    _setup(t)
    st = _state(t)
    t.ret = 'r0'
    return [st]


def tm_input_test(t):
    _text(t)
    _setup(t)
    st = _state(t)
    t.ret = 'r0'
    return [st]
