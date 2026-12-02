"""tests for match_test/src/tm_pages_a.c (tools/difftest.py with IKA_PROG=test; match/GUIDE.md says how they are written).
The whole of each routine runs deep: the page loader, the pad reader and the input update run the test program's own
code, with its page sets, cells and pads given as junk or as made-up page data. The text drawn by the time routines
(FUN_8c04f594, the test program's vsprintf-based text) is replaced by a recorder that notes its arguments."""
from model import _Calls

TEXT_DRAW = 0x8C04F594
SEL = 0x8C0823FC            # int: not 0 selects the second page set
TABLE = 0x8C082404          # the page sets' table, 0xAC bytes a set: rows +0x94, columns +0x96, count +0x97
PAGES = 0x8C0838D8         # the pages, 0x200 bytes a set
OFFS = 0x8C0876D8          # the pages' offsets, 0x400 bytes a set: the text block at +0x80, the numbers at +0x84
CELLS = 0x8C0BA694         # the text cells, 16 bytes a row
ATTR = 0x8C0BA6D4          # the attribute byte
NUMS = 0x8C0BA494          # the numbers (shorts)
PADS = 0x8C0BA6E0          # the pointers to the two pads' work
STATUS = 0x8C081448        # the status block: byte 5 holds the switches 0x10 and 0x20
LINE1 = 0x8C0BA6EC         # the input lines' states (4 bytes each)
LINE2 = 0x8C0BA6E8


def _bytes_at(t, addr, data):
    for i, b in enumerate(data):
        t.poke8(addr + i, b)


def _junk(t, addr, n):
    _bytes_at(t, addr, [t.rng.randrange(256) for _ in range(n)])


def _block(t, s, off_at, marker_odds):
    """one page block of set s: its offset at OFFS + 0x400 s + off_at (junk after the marker, which is 1 most of the
    time, else 0, 2 or 255); the block lies at PAGES + 0x200 s + offset"""
    off = t.rng.randint(0x10, 0x80) if off_at == 0x80 else t.rng.randint(0x80, 0x100)
    t.poke32(OFFS + 0x400 * s + off_at, off)
    marker = 1 if t.rng.random() < marker_odds else t.rng.choice([0, 2, 255])
    data = [t.rng.randrange(256) for _ in range(0x44)]
    data[0] = marker
    _bytes_at(t, PAGES + 0x200 * s + off, data)


def _pages(t):
    """the two page sets: their rows (0 to 4), columns (0 to 16) and count (0 to 4), and their blocks; the cells,
    the numbers and the attribute start as junk; the set is picked by SEL"""
    t.poke32(SEL, t.rng.randint(0, 3))
    for s in range(2):
        t.poke8(TABLE + 0xAC * s + 0x94, t.rng.randint(0, 4))
        t.poke8(TABLE + 0xAC * s + 0x96, t.rng.randint(0, 16))
        t.poke8(TABLE + 0xAC * s + 0x97, t.rng.randint(0, 4))
        _block(t, s, 0x80, 0.8)                    # the text block (its offset at +0x80)
        _block(t, s, 0x84, 0.8)                    # the numbers block (its offset at +0x84)
    _junk(t, CELLS, 0x40)
    _junk(t, NUMS, 0x20)
    _junk(t, ATTR, 1)


def _pads(t):
    """the two pads' work (0x20 bytes each, junk), their pointers at PADS"""
    for p in range(2):
        t.poke32(PADS + 4 * p, t.buf(0x20))


def tm_page_load(t):
    _pages(t)
    t.ret = None
    return []


def tm_pad_bits(t):
    _junk(t, CELLS, 0x20)           # the two cell rows: every bit of bytes 0 and 1 is random
    _pads(t)
    t.ret = 'r0'
    return [t.rng.randint(0, 1)]


def tm_input_update(t):
    _pages(t)
    _pads(t)
    t.poke8(STATUS + 5, t.rng.randrange(256))
    _junk(t, LINE1, 4)
    _junk(t, LINE2, 4)
    t.ret = None
    return []


def _time(t):
    x = t.u32(0, 0x3FF)
    y = t.u32(0, 0x1FF)
    if t.rng.random() < 0.2:
        secs = 0xFFFFFFFF                   # -1: too long to show
    else:
        secs = t.rng.choice([t.u32(0, 100), t.u32(0, 90000), t.u32(0, 0x7FFFFFFE)])
    return x, y, secs


def _text(t, numbers, secs):
    """the text routine as a recorder: it notes its floats and its format, and the numbers after it when there are
    any (the -1 path draws OVERFLOW, with no numbers: its stack beyond the format is the routine's own)"""
    calls = _Calls(t)
    calls.replace(TEXT_DRAW, sig='ff----p' + ('i' * numbers if secs != 0xFFFFFFFF else ''))


def tm_time_dhms(t):
    x, y, secs = _time(t)
    _text(t, 4, secs)
    t.ret = None
    return [x, y, secs]


def tm_time_hms(t):
    x, y, secs = _time(t)
    _text(t, 3, secs)
    t.ret = None
    return [x, y, secs]


def tm_time_ms(t):
    x, y, secs = _time(t)
    _text(t, 2, secs)
    t.ret = None
    return [x, y, secs]
