"""tests for match/src/rank.c (tools/difftest.py; match/GUIDE.md says how they are written)"""
import itertools
import struct

from common import ARENA
from model import _Calls

RANK_SET, RANK_POS, SCORES_A, SCORES_B, TABLE = 0x8C174E18, 0x8C1E7D40, 0x8C1E7D9C, 0x8C1E7DCC, 0x8C1E4060
STAGE_UNK18, G_MODE_PREV = 0x8C1E7D3C, 0x8C174E24
STAMP_RTC = 0x8C029EC6
TEXT_DRAW, SIDE_POS = 0x8C07C8D4, 0x8C07CB64
STRINGS = 0x8C0E018C          # the pool of strings the labels use (STR(off) in rank.c)

SIGS = {}

UNREACHED = {
    'rank_draw': 'the player is 0 or 1 (the two pads): the defaults of the tests "player == 0 or 1" (8C08497E, '
                 '8C084CFA) and the two branches that only a player 2 would take (the name entry is 0 or 1)',
}


def _text_draw_recorder(t, cell):
    """text_draw replaced, in both runs, by a recorder of its flags, its angle, its string (to the end, at most 24
    characters) and the three floats of its position: the log's comparison shows every line drawn"""
    # the three floats of the position, then (only when flags bit 1 is set: the scale is read) its two scale floats
    code = [0xD116, 0x6012, 0xE200 | 1, 0x2022, 0x7004, 0x2042, 0x7004, 0x2072, 0x7004, 0xE318,
            0x6254, 0x2020, 0x7001, 0x2228, 0x8901, 0x4310, 0x8BF8, 0x7003, 0xE2FC, 0x2029,
            0x6262, 0x2022, 0x7004, 0x7604, 0x6262, 0x2022, 0x7004, 0x7604, 0x6262, 0x2022, 0x7004,
            0xE302, 0x2348, 0x8908, 0x6262, 0x2022, 0x7004, 0x7604, 0x6262, 0x2022, 0x7004, 0x7604,
            0x2102, 0x000B, 0xE000, 0x0009]
    rec = t.bytes(struct.pack('<%dH' % len(code), *code) + struct.pack('<I', cell))
    jump = struct.pack('<3H', 0xD001, 0x402B, 0x0009) + (b'\x09\x00' if TEXT_DRAW % 4 == 0 else b'')
    for i, x in enumerate(jump + struct.pack('<I', rec)):
        t.poke8(TEXT_DRAW + i, x)


def _calls(t, *specs):
    """the callees (addr, sig, returned value, mem, put) replaced by recorders; text_draw by its own"""
    c = _Calls(t)
    cell = t.words([t.buf(0x6000)])
    c.cell = cell
    _text_draw_recorder(t, cell)
    for tag, spec in enumerate(specs, 2):
        addr, sig, ret = spec[:3]
        mem = spec[3] if len(spec) > 3 else ()
        put = spec[4] if len(spec) > 4 else ()
        c.replace(addr, sig, ret, tag, mem, put)
    return c


def _stamp(t):
    """the RTC's date into the stamp (year, month, day) the routine reads: the recorder puts it"""
    year = t.rng.choice((2001, 2026, 2000, 1999, 2010, 2030, 2009))
    stamp = year | t.rng.choice((1, 12, 7)) << 16 | t.rng.randrange(1, 32) << 24
    _calls(t, (STAMP_RTC, '-', 0, (), ((0, [stamp]),)))


NAMES = [b'   ', b'AAA', b'SEX', b'XXX', b'XX ', b'X X', b'ABC', b'TRE', b'H !', b'Q9!', b'   ']
_names = itertools.cycle(NAMES)


def _name_work(t, name):
    """a name entry's work (NameWork): the name at +11 and its NUL at +14; the rest junk"""
    w = bytearray(t.rng.randrange(256) for _ in range(0x18))
    w[11:14] = name
    w[14] = 0
    return t.bytes(bytes(w))


def rank_insert(t):
    r = t.rng
    t.poke8(RANK_SET, r.choice((0, 1, 2)))
    t.poke8(STAGE_UNK18, r.choice((0, 0, 1)))
    t.poke8(G_MODE_PREV, r.choice((12, 6, 7, 8, 10, 12)))
    for k in range(6):
        t.poke8(RANK_POS + k, r.choice((0xFF, 0, 1, 2, 9, 17, 18, 19, 19, r.randrange(20))))
    for i in range(0x30 * 2 + 0x30 + 0x30):
        t.poke8(SCORES_A + i, r.randrange(256))
    for s in range(3):
        for b in range(12):
            for e in (17, 18, 19):
                for j in range(16):
                    t.poke8(TABLE + s * 0xF00 + b * 0x140 + e * 16 + j, r.randrange(256))
    _stamp(t)
    pl = r.randrange(2)
    name = t.bytes(bytes(r.choice(b'ABCDEFXYZ 0123 !?') for _ in range(3)) + b'\0')
    return [pl, name]


def name_fix(t):
    name = next(_names)
    return [_name_work(t, name)]


def rank_enter(t):
    r = t.rng
    t.poke8(STAGE_UNK18, r.choice((0, 1)))
    t.poke8(G_MODE_PREV, r.choice((12, 7)))
    for k in range(6):
        t.poke8(RANK_POS + k, r.choice((0xFF, 0, 5, 19, r.randrange(20))))
    for i in range(0x30 * 3):
        t.poke8(SCORES_A + i, r.randrange(256))
    for s in range(3):
        for b in range(12):
            for j in range(16):
                t.poke8(TABLE + s * 0xF00 + b * 0x140 + 19 * 16 + j, r.randrange(256))
    _stamp(t)
    name = next(_names)
    w = _name_work(t, name)
    return [r.randrange(2), w]


# 25 codes: a cycle of the length of the calls, so that any 25 in turn are all of them
_char_codes = itertools.cycle([0x40, 0x41, 0x5A, 0x5B, 0x64, 0x65, 0x66, 0x6B, 0x6C, 0x6D, 0x6E, 0x3F, 0x141, 0x2A, 0x2B, 0x63, 0x67, 0x68, 0x69, 0x6A, 0x20, 0x00, 0xFF, 0x5F, 0x60])


def name_char(t):
    t.ret = 'r0'
    return [next(_char_codes)]


def name_code(t):
    t.ret = 'r0'
    return [t.rng.choice((t.u32(0, 255), 0x41, 0x5A, 0x2F, 0x30, 0x39, 0x3A, 0x21, 0x3F, 0x40, 0x23, 0x20,
                          0x61, 0x7A, 0x141, 0x2A, 0x5B))]


def _label(t):
    # no scale bit: name_draw_* are only called with flags that leave it clear (their pos has no scale set)
    flags = t.rng.choice((0x4000000, 0x14000000, 0x4000200, 0, 0x2500000C, 0x4000102)) & ~2
    return [flags, t.f(-200, 600), t.f(-100, 500)]


def name_draw_sp(t):
    _calls(t)
    return _label(t)


def name_draw_bs(t):
    _calls(t)
    return _label(t)


def name_draw_ed(t):
    _calls(t)
    return _label(t)


# rank_draw's cases, in turn: (player, cursor, letter, blink, name, ranks of the six boards (0xFF: none), unk_18,
# g_frame's bit 1, timer)
_draw_cases = itertools.cycle([
    (0, 0, 0x41, 0, b'ABC', (0xFF, 0, 1, 2, 5, 19), 0, 0, 0),
    (1, 1, 0x6C, 0, b'A B', (1, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF), 0, 2, 2000),
    (0, 2, 0x6D, 1, b'AB ', (2, 3, 0xFF, 0xFF, 0xFF, 0xFF), 1, 0, 3600),
    (1, 3, 0x6E, 0, b'XYZ', (0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF), 0, 2, 7199),
    (0, 3, 0x6E, 1, b'   ', (0, 0xFF, 0xFF, 19, 0xFF, 0xFF), 1, 2, 9000),
    (1, 0, 0x50, 0, b'9Q!', (19, 18, 0xFF, 0, 0xFF, 0xFF), 0, 0, 60),
    (0, 1, 0x6C, 1, b'AB9', (0xFF, 0xFF, 0xFF, 0xFF, 0, 1), 1, 2, 120),
    (1, 2, 0x6D, 0, b' A ', (0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF), 0, 0, 50),
    (0, 2, 0x6E, 0, b'ZZZ', (4, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF), 1, 2, 4000),
    (1, 0, 0x6C, 0, b'Q  ', (0xFF, 0xFF, 2, 0xFF, 0xFF, 0xFF), 0, 0, 0),
])


def rank_draw(t):
    pl, cursor, letter, blink, name, ranks, unk18, bit, timer = next(_draw_cases)
    r = t.rng
    t.poke8(STAGE_UNK18, unk18)
    t.poke32(0x8C174E00, bit & 2 | r.randrange(2) << 5)
    for k, v in enumerate(ranks):
        t.poke8(RANK_POS + k, v)
    for i in range(0x80):
        t.poke8(SCORES_A + i, r.randrange(256))
    w = bytearray(r.randrange(256) for _ in range(0x18))
    w[2] = pl
    struct.pack_into('<H', w, 4, r.randrange(3))
    struct.pack_into('<H', w, 6, timer)
    w[8] = letter
    w[9] = blink
    w[10] = cursor
    w[11:14] = name
    w[14] = 0
    flags = r.choice((0, 0x10000000))
    _calls(t)
    return [t.bytes(bytes(w)), flags]
