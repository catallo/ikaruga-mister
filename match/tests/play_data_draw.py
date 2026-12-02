"""tests for match/src/play_data_draw.c (tools/difftest.py; match/GUIDE.md says how they are written). The work is the timeout
task's 4 bytes (the count at +1 is the alpha). The stage's state, the settings and g_frame are poked per call from CASES
(the players' title, the score set, the chapters with a full chain, the frame's blink, the difficulty, the extend and the
stock); the scores and chains are random words and halfwords. text_draw is a recorder noting its flags, its string (32 bytes)
and its position (x, y, z); side_pos and sprintf run as the game's own."""
import random
import struct


STAGE = 0x8C1E7D24
G_FRAME = 0x8C174E00
DIFF, EXTEND, STOCK = 0x8C174E18, 0x8C174E10, 0x8C174E1C
TEXT_DRAW = 0x8C07C8D4
COLOR_A = 0x8C0DD998
UNREACHED = {'play_data_draw': 'the chapter loop\'s first test (8C0D3096, 5 >= 1 on the constant 1) always holds, so its exit (8C0D309C) never runs'}
SIGS = {}


def _cases():
    c = []
    for s27 in (0, 1, 2):
        for dots in ((2, 3), (5, 0), (0, 5), (3, 3), (5, 5), (4, 4)):
            for fr in (0, 0x1F, 0x20, 0x5F, 0x67):
                c.append(dict(s18=0, s1b=s27, dots=dots, frame=fr))
    for dots in ((5, 5), (5, 4), (4, 5), (2, 3), (5, 0), (0, 5)):
        for fr in (0, 0x1F, 0x20, 0x5F, 0x67):
            c.append(dict(s18=1, dots=dots, frame=fr))
    for diff in (0, 1, 2, 3):
        for ext in (0, 1, 2, 3):
            c.append(dict(s18=0, s1b=diff % 3, diff=diff, ext=ext, dots=(5, 0), frame=0x40 + diff))
    for s18 in (0, 1, 2):
        c.append(dict(s18=s18 % 2 if s18 < 2 else 1, dots=(5, 5), frame=3, stock=s18 * 4))
    return c


CASES = _cases()


def _text_draw_recorder(t, addr):
    """text_draw becomes a recorder (the same in both runs) that logs its flags, angle, the position's three floats and the
    string up to its NUL (what follows it is the caller's stack junk, which differs with the frame's layout)"""
    log = t.buf(0x1000)
    cell = t.words([log])
    code = [0, 0x6012, 0xE201, 0x2022, 0x7004,          # mov.l cell,r1; mov.l @r1,r0; mov #1,r2; mov.l r2,@r0; add #4,r0
            0x2042, 0x7004, 0x2072, 0x7004,             # flags (r4), angle (r7)
            0x6363] + [0x6236, 0x2022, 0x7004] * 3 + [  # mov r6,r3; three words from the position
            0x6353,                                     # mov r5,r3
            0x6234, 0x622C, 0x2020, 0x7001, 0x2228, 0x8BF9,     # bytes up to the NUL
            0x7003, 0x4009, 0x4008,                     # r0 = (r0 + 3) & ~3
            0x2102, 0x000B, 0x0009]                     # mov.l r0,@r1; rts; nop
    code[0] = 0xD100 | (len(code) * 2 - 4) // 4         # mov.l literal,r1: the log's cell
    rec = t.bytes(struct.pack('<%dH' % len(code), *code) + struct.pack('<I', cell))
    jump = struct.pack('<3H', 0xD001, 0x402B, 0x0009) + (b'\x09\x00' if addr % 4 == 0 else b'')
    for i, x in enumerate(jump + struct.pack('<I', rec)):
        t.poke8(addr + i, x)


def _index(t, name):
    for s in range(len(CASES) + 64):
        if random.Random(s * 7919 + len(name)).getstate() == t.rng.getstate():
            return s
    return 0


def _f(x):
    return struct.unpack('<I', struct.pack('<f', x))[0]


def play_data_draw(t):
    t.ret = None
    i = _index(t, 'play_data_draw')
    o = CASES[i % len(CASES)]
    r = t.rng
    _text_draw_recorder(t, TEXT_DRAW)
    t.poke8(STAGE + 0x18, o['s18'])
    t.poke8(STAGE + 0x1B, o.get('s1b', r.randrange(256)))
    t.poke8(STAGE + 0x5C, o['dots'][0])
    t.poke8(STAGE + 0x5D, o['dots'][1])
    for off in range(0x78, 0x110, 4):
        t.poke32(STAGE + off, r.choice((r.getrandbits(32), r.randrange(100000), r.randrange(10))))
    t.poke32(G_FRAME, o['frame'] | r.choice((0, 0x100, 0xFFFFFF00)) & 0xFFFFFFFF)
    t.poke8(DIFF, o.get('diff', r.randrange(4)))
    t.poke8(EXTEND, o.get('ext', r.randrange(4)))
    t.poke8(STOCK, o.get('stock', r.randrange(10)))
    t.poke32(COLOR_A, r.getrandbits(32))
    t.bytes(bytes(0x18))
    return [t.bytes(bytes([r.randrange(256), r.randrange(256), 0, 0]))]


play_data_draw.calls = len(CASES)
