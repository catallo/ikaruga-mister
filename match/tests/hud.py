"""tests for match/src/hud.c (tools/difftest.py; match/GUIDE.md says how they are written)"""
import itertools
import struct

from common import ARENA
from cont import _calls, _work

HUD_UPDATE = 0x8C0860BC
STAGE, SHIPS = 0x8C1E7D24, 0x8C1E7E88
G_FRAME, G_FRAME_RUN, G_MODE_PREV, E40, E4C, SLIDE_OK = 0x8C174E00, 0x8C174E04, 0x8C174E24, 0x8C174E40, 0x8C174E4C, 0x8C200DEC
CREDIT_MSG, DRAW_BLEND, SPRITE_DRAW = 0x8C080370, 0x8C07AFB0, 0x8C07C5F0
LINE_START, LINE_STRIP, LINE_END = 0x8C055EC0, 0x8C055EA4, 0x8C055F02
POLY_START, POLY_DATA, POLY_END = 0x8C0563AC, 0x8C056400, 0x8C0563DA
TASK_CREATE = 0x8C079314
SNAPS = ('stage1_a', 'stage1_b', 'stage1_c', 'stage1_d')

SIGS = {}


def _sprite_recorder(t, cell):
    """sprite_draw_pos replaced, in both runs, by a recorder of its flags, its id and the position's three floats
    (and, when the flags have bit 1 (scaled), the scale's two): the log shows every sprite drawn"""
    code = [('lit', 1), 0x6012, 0xE200 | 7, 0x2022, 0x7004,        # r1 = cell; r0 = the log; tag 7
            0x2042, 0x7004, 0x2052, 0x7004]                          # flags, id
    for _ in range(3):
        code += [0x6266, 0x2022, 0x7004]                            # mov.l @r6+,r2; mov.l r2,@r0; add #4,r0
    code += [0x6243, 0xE302, 0x2238, 0x8905]                        # r2 = flags; tst #2: bt over the next six
    for _ in range(2):
        code += [0x6266, 0x2022, 0x7004]
    code += [0x2102, 0x000B, 0xE000]                                # the log's end; rts; mov #0,r0
    if len(code) % 2:
        code.append(0x0009)
    out, lits = [], [cell]
    for i, c in enumerate(code):
        if isinstance(c, tuple):
            at = len(code) * 2
            c = 0xD000 | c[1] << 8 | (at - ((2 * i + 4) & ~3)) // 4
        out.append(c)
    rec = t.bytes(struct.pack('<%dH' % len(out), *out) + struct.pack('<I', cell))
    jump = struct.pack('<3H', 0xD001, 0x402B, 0x0009) + (b'\x09\x00' if SPRITE_DRAW % 4 == 0 else b'')
    for i, x in enumerate(jump + struct.pack('<I', rec)):
        t.poke8(SPRITE_DRAW + i, x)


def _ship(snap, t, pl, state, side):
    ship = snap.r32(SHIPS + 4 * pl)
    t.poke8(ship + 3, state)
    t.poke8(ship + 6, side)


def _hud(snap, t, pl):
    """a HUD's work of the player from the snapshot"""
    for w in snap.tasks(HUD_UPDATE):
        if snap.r8(w) == pl:
            return w
    return snap.tasks(HUD_UPDATE)[0]


# hud_update's cases: (the player's power, the chain byte, the shown power: None the same as the power)
POWER = [0, 5, 10, 17, 120, 99, 1, 60, 31, 9, 40, 3, 100, 119, 70, 8]
_n = {'hud_update': 0, 'hud_draw': 0}


def hud_update(t):
    snap = t.snapshot(t.rng.choice(SNAPS))
    n = _n['hud_update']
    _n['hud_update'] = n + 1
    pl = n & 1
    w = _hud(snap, t, pl)
    pl = snap.r8(w)
    power = POWER[(n >> 1) % len(POWER)] if n % 5 else t.u32(0, 120)
    t.poke8(STAGE + pl, power)
    t.poke8(w + 1, power if n % 7 == 3 else t.rng.choice((power + 1, 0xFF, 0)) & 0xFF)
    t.poke8(w + 2, t.u32(0, 12))
    t.poke8(w + 3, t.u32(0, 12))
    t.poke8(w + 4, t.rng.choice((0, 0x3E, 0x3F, 0x40, 0x7F, 0x7E, t.u32(0, 255))))
    t.poke8(w + 5, t.rng.choice((0, 1, 1)))
    chain = t.rng.choice((0x10, 0x11, 0x12, 0x13, 0x20, 0x21, 0x22, 0x23, 0, 3, 0x30))
    t.poke8(STAGE + 0x0A + pl, chain)
    kills, dark = chain & 15, ((chain >> 4) & 1) == 0
    same = t.u32(0, 2) == 0
    t.poke8(w + 6, kills if same else t.rng.choice((0, 1, 2, 3, 0xFF)))
    t.poke8(w + 7, dark if same else t.rng.choice((0, 1)))
    t.poke8(w + 8, t.rng.choice((0, 1, 2, 3)))
    t.poke8(w + 9, t.rng.choice((0xFF, 0, 1, 2, 3, 4, 0x3E, 0x80)))
    t.pokef(w + 0xC, t.rng.choice((0.0, 50.0, 99.0, 99.9, 100.0, 120.0)))
    t.pokef(w + 0x10, t.rng.choice((0.0, 0.25, 1.0, 1.25, 1.5, 1.75)))
    t.poke8(SLIDE_OK, t.rng.choice((0, 0, 0x7F, 0x80, 0xFF)))
    t.poke32(G_FRAME_RUN, t.u32(0, 7))
    for p in (0, 1):
        _ship(snap, t, p, 2, t.u32(0, 1))
    return [w]


def hud_create(t):
    return [t.u32(0, 1)]


# hud_draw's cases: (player, ship state, g_frame, stage flag +0x18, flags [1], [2], [7], practice (8C174E40), previous
# scene, 8C174E4C, chain_on, chain_n, chain_time, chain_dark, cells)
DRAW = [
    (0, 4, 0x00, 0, 0, 0, 0, 0, 3, 0, 1, 2, 4, 0, 6),      # out of the game: the credit message (+0x18 clear)
    (1, 4, 0x10, 1, 0, 0, 0, 0, 3, 0, 1, 2, 4, 0, 6),      # no flags, the first half of the frames: nothing
    (1, 4, 0x90, 1, 0, 0, 0, 0, 3, 0, 1, 2, 4, 0, 6),      # the second half: the message
    (0, 4, 0x10, 1, 1, 0, 0, 0, 3, 0, 1, 2, 4, 0, 6),
    (0, 4, 0x10, 1, 0, 1, 0, 0, 3, 0, 1, 2, 4, 0, 6),
    (0, 2, 0x00, 1, 0, 0, 0, 0, 3, 0, 1, 0, 0, 0, 0),      # in the game, +0x18 set, the first half: TOTAL, player 1
    (1, 2, 0x20, 1, 0, 0, 0, 1, 6, 0, 1, 1, 0xFF, 1, 3),   # player 2: TOTAL when 8C174E4C bit 0 is clear
    (1, 2, 0x20, 1, 0, 0, 0, 1, 6, 1, 1, 1, 3, 1, 3),      # ... not drawn when it is set
    (0, 2, 0xA0, 1, 0, 0, 0, 0, 3, 0, 1, 3, 0x3E, 0, 12),  # the second half: the name and the score
    (1, 2, 0x00, 0, 0, 0, 0, 1, 6, 0, 1, 3, 1, 1, 12),     # +0x18 clear: the name; practice in scene 6: lives "-"
    (0, 2, 0x00, 0, 0, 0, 1, 1, 3, 0, 1, 3, 2, 1, 5),      # the gauge held (flag [7])
    (0, 2, 0x00, 1, 0, 0, 0, 0, 6, 0, 0, 2, 2, 0, 0),      # no chain counter, no cells
    (1, 2, 0x30, 1, 0, 0, 0, 0, 6, 0, 1, 1, 1, 1, 1),      # chain of 1: the flash on the last one
    (0, 2, 0x30, 1, 0, 0, 0, 0, 6, 0, 1, 2, 0x20, 0, 9),   # chain of 2 (the flash only on the second)
    (1, 2, 0x30, 1, 0, 0, 0, 0, 6, 0, 1, 3, 0x3C, 1, 12),  # chain of 3 (every one flashes, m = 2)
    (0, 2, 0x30, 1, 0, 0, 0, 0, 6, 0, 1, 3, 2, 0, 12),
    (1, 2, 0x30, 1, 0, 0, 0, 0, 6, 0, 1, 2, 5, 1, 8),
    (0, 2, 0x30, 1, 0, 0, 0, 0, 6, 0, 1, 1, 0xFF, 0, 8),   # chain_time -1: no flash
    (0, 2, 0x30, 1, 0, 0, 0, 0, 6, 0, 1, 2, 7, 1, 8),
    (1, 2, 0x30, 1, 0, 0, 0, 0, 6, 0, 1, 2, 8, 0, 8),
    (1, 2, 0x30, 1, 0, 0, 0, 0, 6, 0, 1, 2, 3, 0, 8),
    (1, 4, 0x80, 1, 0, 0, 0, 0, 3, 0, 1, 2, 4, 0, 6),      # the frame's low byte 0x80: the message
    (0, 2, 0x80, 1, 0, 0, 0, 0, 3, 0, 1, 2, 4, 0, 6),      # in the game: the name and score
    (0, 2, 0x7F, 1, 0, 0, 0, 0, 3, 0, 1, 2, 4, 0, 6),      # 0x7F: TOTAL
]
_cases = itertools.cycle(DRAW)


def hud_draw(t):
    snap = t.snapshot(t.rng.choice(SNAPS))
    pl, state, frame, f18, fl1, fl2, fl7, e40, prev, e4c, on, cn, ct, dark, cells = next(_cases)
    w = _hud(snap, t, pl)
    t.poke8(w, pl)
    _ship(snap, t, pl, state, t.u32(0, 1))
    t.poke32(G_FRAME, frame + (t.u32(0, 3) << 8))
    t.poke8(STAGE + 0x18, f18)
    t.poke8(STAGE + 0x27, fl1)
    t.poke8(STAGE + 0x28, fl2)
    t.poke8(STAGE + 0x2D, fl7)
    t.poke8(STAGE + 2 + pl, t.u32(0, 9))
    t.poke32(STAGE + 0x68, t.rng.choice((0, 12345, t.u32(0, 99999999))))
    t.poke32(STAGE + 0x6C, t.rng.choice((0, 777, t.u32(0, 99999999))))
    t.poke8(E40, e40)
    t.poke8(G_MODE_PREV, prev)
    t.poke8(E4C, e4c | t.u32(0, 1) * 2)
    t.poke8(w + 2, cells)
    t.poke8(w + 5, on)
    t.poke8(w + 7, dark)
    t.poke8(w + 8, cn)
    t.poke8(w + 9, ct)
    t.pokef(w + 0xC, t.rng.choice((0.0, 12.5, 100.0)))
    c = _calls(t, (CREDIT_MSG, 'i', 0, ()), (DRAW_BLEND, 'i', 0, ()), (LINE_START, 'fii', 0, ()),
               (LINE_STRIP, 'pfi', 0, [(0, 10, 0, 4)]), (LINE_END, '', 0, ()), (POLY_START, 'i', 0, ()),
               (POLY_DATA, 'pi', 0, [(0, 16, 0, 4)]), (POLY_END, '', 0, ()))
    _sprite_recorder(t, c.cell)
    return [w]
