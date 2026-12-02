"""tests for match_test/src/tm_page2.c (tools/difftest.py with IKA_PROG=test; match/GUIDE.md says how they are written).
The text drawn (tm_text_draw, the 16-dot font's drawing) is replaced by a recorder that notes the string (32 bytes), the
position (three floats) and the flag; tm_text_printf itself runs deep (its vsprintf is the C library's). The page state
and the input lines are given junk where the routine does not set them. The probe buffer's settings (+18 the player
stock, +19 the difficulty, +20 the extend) are poked. Each call of a test takes the next case in turn (the calls are
made in order), so every case runs in the 25 calls."""
import itertools

from model import _Calls

TEXT_DRAW = 0x8C04F294
PROBE = 0x8C0BA990          # tm_probe_buf: the settings at +18 (player stock), +19 (difficulty), +20 (extend)
FLAGS_A = 0x8C0BA6E8        # tm_flags_a: the move input's state, byte 2
FLAGS_B = 0x8C0BA6EC        # tm_flags_b: the change input's state, byte 2

_CASE_A = itertools.count()
_CASE_B = itertools.count()


def _flags(t, addr, v):
    for i in (0, 1, 3):
        t.poke8(addr + i, t.rng.randrange(256))
    t.poke8(addr + 2, v)


def tm_assign_page(t):
    r = t.rng
    c = _Calls(t)
    c.replace(TEXT_DRAW, 'ib32b12i')
    # the cases, in turn: the change input on each row (on 3, EXIT), the move input from a row and past row 3 (round
    # to 0), the cursor off the four rows, and no input; the flags' nonzero values are random
    case = next(_CASE_A) % 8
    on = r.choice((1, 0x80, 0xFF))
    cursor, fa, fb = {0: (0, 0, on), 1: (1, 0, on), 2: (2, 0, on), 3: (3, 0, on), 4: (r.randrange(4), on, 0),
                      5: (3, on, 0), 6: (r.choice((4, 5)), 0, on), 7: (r.randrange(4), 0, 0)}[case]
    st = t.words([(cursor & 0xFFFF) << 16 | r.randrange(0x10000)])     # page (junk), cursor
    _flags(t, FLAGS_A, fa)
    _flags(t, FLAGS_B, fb)
    t.poke8(PROBE + 18, r.randrange(256))            # the player stock (the routine's +1 wraps it from 9 to 1)
    t.poke8(PROBE + 19, 3 if case == 0 else r.randrange(4))   # the difficulty (0 to 3, 3 wraps to 0)
    t.poke8(PROBE + 20, 3 if case == 1 else r.randrange(4))   # the extend (0 to 3, 3 wraps to 0)
    t.ret = 'r0'
    return [st]


def tm_clear_page(t):
    r = t.rng
    c = _Calls(t)
    c.replace(TEXT_DRAW, 'ib32b12i')
    # the cases, in turn: YES (cursor 0) clears, NO (cursor 1) and done leave, the move toggles the choice, and the
    # move does nothing once done
    case = next(_CASE_B) % 7
    on = r.choice((1, 0x80, 0xFF))
    cursor, done, fa, fb = {0: (0, 0, 0, on), 1: (1, 0, 0, on), 2: (0, 1, 0, on), 3: (0, 0, on, 0),
                            4: (1, 1, on, 0), 5: (1, 0, on, 0), 6: (r.randrange(2), 0, 0, 0)}[case]
    st = t.words([(cursor & 0xFFFF) << 16 | r.randrange(0x10000),          # page (junk), cursor
                  (r.randrange(0x10000) << 16) | (done & 0xFFFF)])         # blink (junk), done
    _flags(t, FLAGS_A, fa)
    _flags(t, FLAGS_B, fb)
    t.ret = 'r0'
    return [st]
