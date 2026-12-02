"""tests for match_test/src/tm_page3.c (tools/difftest.py with IKA_PROG=test; match/GUIDE.md says how they are written).
The bookkeeping page runs deep: its text and time routines run the test program's own code (vsprintf included), with
the text drawing (tm_text_draw) a recorder that notes its arguments. The two directions run deep too: the sine and
cosine are the game's own."""
from model import _Calls


class _BigCalls(_Calls):
    """the recorder of model.py with a larger log: the histogram calls the text drawer about 80 times, more than
    _Calls's 0x600 bytes hold (its log would run into the next memory)"""

    def __init__(self, t):
        self.t = t
        self.cell = t.words([t.buf(0x3000)])

PAGE = 0x8C0BA6D8          # the page state (TmPageState): the page at +0; the bookkeeping page's step is at +4
FLAGS_B = 0x8C0BA6EC       # tm_flags_b: byte 2 set (a key) moves the bookkeeping page on
PROBE = 0x8C0BA990         # tm_probe_buf: the figures the bookkeeping page reads
TEXT_DRAW = 0x8C04F294     # tm_text_draw: a recorder


def _secs(t):
    """a time in seconds: a short one, a long one, a very long one, or -1 (none)"""
    return t.rng.choice((0xFFFFFFFF, t.u32(0, 100), t.u32(0, 90000), t.u32(0, 0x7FFFFFFE)))


def tm_bookkeeping(t):
    r = t.rng
    c = _BigCalls(t)
    c.replace(TEXT_DRAW, 'ib48b12i', 0)          # the text drawn (its first 48 bytes), its position, flag2
    # the page state: its page and step as junk above the low halves (the routine reads the low halves only)
    step = r.choice((0, 0, 1, 1, 2))
    t.poke32(PAGE, r.getrandbits(32))
    t.poke32(PAGE + 4, (r.getrandbits(16) << 16) | step)
    # the key: set (a key pressed, 2 times in 5) or not
    t.poke8(FLAGS_B + 2, r.choice((0, 0, r.randrange(1, 256))))
    for k in (0, 1, 3):
        t.poke8(FLAGS_B + k, r.randrange(256))
    # the figures: the number of games (none, none-or-zero, a few), the times, the histogram
    games = r.choice((-1, 0, 1, r.randrange(2, 40), r.randrange(2, 40)))
    t.poke32(PROBE + 0x3C1C, games & 0xFFFFFFFF)
    t.poke32(PROBE + 0x3C20, _secs(t))
    t.poke32(PROBE + 0x3C24, _secs(t))
    t.poke32(PROBE + 0x3C28, -1 & 0xFFFFFFFF if r.random() < 0.2 else _secs(t))
    t.poke32(PROBE + 0x3C2C, -1 & 0xFFFFFFFF if r.random() < 0.3 else _secs(t))
    for i in range(21):
        if r.random() < 0.4:
            n = -1
        else:
            n = r.randrange(0, 60)
        t.poke32(PROBE + 0x3C30 + 4 * i, n & 0xFFFFFFFF)
    t.ret = 'r0'
    return [PAGE]


def _dirs(t):
    """a direction's arguments: the position (not read), the angle (0 and the small ones often, or any), two outputs of junk"""
    angle = t.rng.choice((0, 0, 1, 2, 0xFFFFFFFF, t.u32(0, 0x100), t.u32(0, 0xFFFFFFFF)))
    t.ret = None
    return [t.buf(12), angle, t.buf(8), t.buf(8)]


def tm_dirs_angle(t):
    return _dirs(t)


def tm_dirs_angle_plus90(t):
    return _dirs(t)
