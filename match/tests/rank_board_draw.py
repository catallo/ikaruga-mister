"""tests for match/src/rank_board_draw.c (tools/difftest.py; match/GUIDE.md says how they are written). The work (0x21C bytes after the
task's header) is made per case from CASES: the two lists' chapters and difficulties, the phase, the hold, the bar's side,
the blink count and the difficulty setting, and each row's levels (0, or not, at either column). The backup's records of
every difficulty 0 to 2 and chapter 0 to 11 are random (the chain just under, at and over 100; the ship byte 0xFF or a
mark; the name's bytes; the date). side_pos and sprintf run as the game's own; text_draw, rank_text_draw, text_printf,
sprite_draw_pos, draw_blend and njDrawPolygon are recorders (one log, in the order called, each noting its arguments, the
position and the string up to its NUL), the same in both runs."""
import random
import struct

from model import _Calls

DIFF = 0x8C174E18
COLOR_A = 0x8C0DD998
BACKUP_RANK = 0x8C1E4060                    # backup.rank[4][12][20] of 16-byte records
TEXT_DRAW, SIDE_POS, SPRITE_DRAW_POS = 0x8C07C8D4, 0x8C07CB64, 0x8C07C5F0
TEXT_PRINTF, DRAW_BLEND, NJ_DRAW_POLYGON, RANK_TEXT_DRAW = 0x8C07CBA0, 0x8C07AFB0, 0x8C056310, 0x8C0D1F60
UNREACHED = {'rank_board_draw': 'the quad is drawn after the branch on the bar\'s side 0 or 2; any other side but 1 and 3 (8C0D2B12: '
                          'the update only makes it 0 to 3) would draw four vertices whose places nothing set, stack junk'}
SIGS = {}


def _cases():
    c = []
    base = dict(cat=(0, 6), set=(0, 1), phase=4, hold=0, turn=0, count=0x2F, diff=1, shown=1, demo=1, blink=True)
    # the arrows: each difficulty and each of the conditions failing in turn
    for diff in (0, 1, 2, 3):
        c.append(dict(base, diff=diff, count=0x30 + diff))
    for key, val in (('shown', 0), ('demo', 0), ('phase', 3), ('hold', 1), ('count', 0x10), ('count', 0x0F), ('count', 0x11)):
        c.append(dict(base, **{key: val}))
    c.append(dict(base, count=0x4F))                    # 0x50 & 0x3F = 0x10 (the arrows are not drawn)
    c.append(dict(base, count=0x40, demo=0, hold=0))
    # the chapters of each list (0, 6 the totals; the others by chains), the lists' difficulties, with and without a list
    for cats in ((0, 6), (1, 7), (2, 8), (3, 9), (4, 10), (5, 11), (-1, 3), (5, -1), (-1, -1), (6, 0), (11, 1)):
        for k, sets in enumerate(((0, 1), (2, 0), (1, 2))):
            c.append(dict(base, cat=cats, set=sets, turn=k, phase=4 if k < 2 else 2, shown=1 if k != 1 else 0))
    # the bar's side
    for turn in (0, 1, 2, 3, 0, 2):
        c.append(dict(base, turn=turn, cat=(2, 8), set=(1, 1)))
    # the header's marks with each of their conditions
    for shown, phase, hold, count in ((1, 4, 0, 0x11), (1, 4, 0, 0x3F), (0, 4, 0, 0x30), (1, 3, 0, 0x30), (1, 4, 1, 0x30),
                                      (1, 4, 0, 0x10), (1, 4, 0, 0x0F)):
        c.append(dict(base, shown=shown, phase=phase, hold=hold, count=count - 1, demo=0, cat=(1, 0), set=(0, 2)))
    return c


CASES = _cases()


def _text_draw_recorder(t, addr, cell):
    """text_draw becomes a recorder that logs, to the shared log, the tag 1, its flags, its angle, the position's three
    floats (and the scale's two when flags bit 1 is set: the others leave them unset) and the string up to its NUL"""
    code = [0, 0x6012, 0xE201, 0x2022, 0x7004,          # mov.l cell,r1; mov.l @r1,r0; mov #1,r2; mov.l r2,@r0; add #4,r0
            0x2042, 0x7004, 0x2072, 0x7004,             # flags (r4), angle (r7)
            0x6363] + [0x6236, 0x2022, 0x7004] * 3 + [  # mov r6,r3; three words from the position
            0xE202, 0x2428, 0x8905] + [0x6236, 0x2022, 0x7004] * 2 + [    # mov #2,r2; tst r2,r4; bt over the scale's two words
            0x6353,                                     # mov r5,r3
            0x6234, 0x622C, 0x2020, 0x7001, 0x2228, 0x8BF9,     # bytes up to the NUL
            0x7003, 0x4009, 0x4008,                     # r0 = (r0 + 3) & ~3
            0x2102, 0x000B, 0x0009]                     # mov.l r0,@r1; rts; nop
    if len(code) % 2:
        code.append(0x0009)
    code[0] = 0xD100 | (len(code) * 2 - 4) // 4         # mov.l literal,r1: the log's cell
    rec = t.bytes(struct.pack('<%dH' % len(code), *code) + struct.pack('<I', cell))
    jump = struct.pack('<3H', 0xD001, 0x402B, 0x0009) + (b'\x09\x00' if addr % 4 == 0 else b'')
    for i, x in enumerate(jump + struct.pack('<I', rec)):
        t.poke8(addr + i, x)


def _index(t):
    for s in range(len(CASES) + 64):
        if random.Random(s * 7919 + len('rank_board_draw')).getstate() == t.rng.getstate():
            return s
    return 0


def _row(r, alpha_on, slide_on, y):
    alpha = r.choice((255, 1, r.randrange(1, 256))) if alpha_on else 0
    slide = r.choice((255, 1, r.randrange(1, 256))) if slide_on else 0
    return struct.pack('<HHfBBBB', r.getrandbits(16), r.getrandbits(16), y, alpha, slide, r.getrandbits(8), r.getrandbits(8))


def _records(r):
    """the backup's rankings of difficulties 0 to 2 (12 chapters of 20 records)"""
    out = bytearray()
    for _ in range(3 * 12 * 20):
        chain = r.choice((0, 5, 99, 100, 101, 1000, 0xFFFF, r.getrandbits(16), r.randrange(200)))
        ship = r.choice((0xFF, 0, 1, 2, 3, 4, 5, r.randrange(6)))
        name = bytes(r.choice((r.randrange(33, 127), r.randrange(65, 91), 0 if r.random() < 0.05 else 65)) for _ in range(3))
        out += struct.pack('<IHHB3sBBBB', r.choice((0, 100000, r.getrandbits(32), r.randrange(10 ** 7))), chain,
                           r.getrandbits(16), ship, name, r.getrandbits(8), r.getrandbits(8), r.getrandbits(8), r.getrandbits(8))
    return bytes(out)


def rank_board_draw(t):
    t.ret = None
    o = CASES[_index(t) % len(CASES)]
    r = t.rng
    log = t.buf(0x40000)
    cell = t.words([log])
    c = _Calls(t)
    c.cell = cell
    _text_draw_recorder(t, TEXT_DRAW, cell)
    c.replace(RANK_TEXT_DRAW, 'ib12p', 0, 2)
    c.replace(TEXT_PRINTF, 'ff----p', 0, 3)
    c.replace(SPRITE_DRAW_POS, 'iib12i', 0, 4)
    c.replace(DRAW_BLEND, 'i', 0, 5)
    c.replace(NJ_DRAW_POLYGON, 'b64ii', 0, 6)
    rec = _records(r)
    for k in range(0, len(rec), 4):
        t.poke32(BACKUP_RANK + k, struct.unpack_from('<I', rec, k)[0])
    t.poke32(COLOR_A, r.getrandbits(32))
    t.poke8(DIFF, o['diff'])
    ys = [r.uniform(-300.0, 500.0) for _ in range(42)]
    rows = b''
    for n in range(42):
        mode = r.randrange(6)
        rows += _row(r, mode != 1 and mode != 4, mode != 2 and mode != 5, ys[n])
        if n % 21 == 0:                                 # the header rows: both columns on in some calls
            rows = rows[:-12] + _row(r, r.random() < 0.8, r.random() < 0.8, ys[n])
    b = bytearray(rows)
    b += struct.pack('<HHhhhhHHfIBBBBBBBBBBBB', o['phase'], o['turn'], o['cat'][0], o['cat'][1], o['set'][0], o['set'][1],
                     r.getrandbits(16), o['hold'], r.uniform(-300.0, 300.0), r.getrandbits(32), o['shown'], 0, 0, 0,
                     o['demo'], 0, 0, 0, o['count'], 0, 0, 0)
    assert len(b) == 0x21C, len(b)
    t.bytes(bytes(0x18))
    return [t.bytes(bytes(b))]


rank_board_draw.calls = len(CASES)
