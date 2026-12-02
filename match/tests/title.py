"""tests for match/src/title.c (tools/difftest.py; match/GUIDE.md says how they are written)"""
import itertools
import struct
from pathlib import Path

from common import ARENA
from main import _addr
from model import _Calls

MENU, BACKUP, PAD_REP, PADS = 0x8C1E7D14, 0x8C1E4044, 0x8C1E7D0C, 0x8C174D70
STAGE, EXTEND, CREDIT = 0x8C1E7D24, 0x8C174E10, 0x8C174D80
PAD_LEFT, PAD_RIGHT = 0x40, 0x80
TEXT_DRAW = 0x8C07C8D4

SIGS = {
    'draw_blend': 'i', 'crt_quad': 'iffff',
    # the title's own pieces, not in this file: the pad's repeat, the fade, the title screen, the menu's stack
    'FUN_8c07f6a8': 'i>i', 'FUN_8c07fe10': '', 'FUN_8c080c34': 'p', 'FUN_8c080e4c': 'p', 'FUN_8c080d20': 'p',
    'snd_midi_play': 'pi>i', 'title_menu': 'p', 'title_bookkeeping': 'p', 'title_config': 'p', 'title_crt': 'p',
    'title_sound': 'p', 'FUN_8c080fd8': 'i', 'backup_apply': '',
}

UNREACHED = {       # the game's own dead code: a range check after an unsigned one, the default of a switch that has all its cases
    'title_menu': 'the cursor is a byte, so "cmp/pz" after "cmp/hi 6" never fails (8C081152)',
    'title_config': 'the same for the cursor (8C0815C2, 8C0818E6); the cursor is a byte',
    'title_bookkeeping': 'the default of the switch over lines 2 to 4 (8C081D02): the line is 2, 3 or 4 there',
    'title_crt': 'the unsigned-to-float fix-up of a count that is never negative (8C081EE0), and the default of the '
                 'colour switch over a row of 0 to 3 (8C081F08)',
    'title_sound': 'the default of the switch over the 3 lines drawn (8C082238)',
}

_main = Path(__file__).resolve().parents[2] / 'work/main.bin'


def _static(addr, n):
    return _main.read_bytes()[addr - 0x8C020000:addr - 0x8C020000 + n]


def _pads(t, pressed0, pressed1):
    """the two pads (their pressed bits, +0x10) and where the game keeps them"""
    for i, v in enumerate((pressed0, pressed1)):
        a = t.buf(0x20)
        struct.pack_into('<I', t.mem, a - ARENA + 0x10, v)
        t.poke32(PADS + 4 * i, a)


def _bits(t):
    return t.rng.choice((0, 0, 1, 2, 4, 8, 3, 0x10, 0x20, 0x400, 0x40, 0x80, 0xC0, 0x47, 0x88, 0xFF08, 0x1000))


def _rep_set(t, rep):
    """the pads' repeat words: rep, (PAD_LEFT or PAD_RIGHT or 0, which word it is in), and other bits (not those)
    in both"""
    bits, w = rep if isinstance(rep, tuple) else (rep, t.rng.randrange(2))
    for i in range(2):
        t.poke32(PAD_REP + 4 * i, (bits if i == w else 0) | t.rng.choice((0, 0x10, 0x3F, 0x100)))


def _work(t, **f):
    """the title task's work (0x20 bytes, TitleWork) after its 0x18-byte header"""
    hdr = t.bytes(bytes(0x18))
    w = bytearray(t.rng.randrange(256) for _ in range(0x20))
    layout = {'loaded': (0, 'B'), 'frames': (2, 'H'), 'timer': (4, 'H'), 'fade': (6, 'B'), 'next_mode': (7, 'B'),
              'coin_sound': (8, 'B'), 'snd_file': (9, 'B'), 'snd_midi': (10, 'B'), 'snd_shot': (11, 'B'),
              'stage': (12, 'B'), 'stage_part': (13, 'B')}
    for k, v in f.items():
        struct.pack_into('<' + layout[k][1], w, layout[k][0], v)
    t.bytes(bytes(w))
    return hdr + 0x18


def _menu(t, cursor, state=1):
    t.poke8(MENU, t.rng.randrange(4))
    t.poke8(MENU + 9, cursor)
    t.poke8(MENU + 10, state)


def _text_draw_recorder(t, cell):
    """text_draw replaced, in both runs, by a recorder of its flags, its angle, its string (to the end, at most 24
    characters) and the three floats of its position: the log's comparison shows every line drawn"""
    code = [0xD110, 0x6012, 0xE200 | 1, 0x2022, 0x7004, 0x2042, 0x7004, 0x2072, 0x7004, 0xE318,
            0x6254, 0x2020, 0x7001, 0x2228, 0x8901, 0x4310, 0x8BF8, 0x7003, 0xE2FC, 0x2029,
            0x6262, 0x2022, 0x7004, 0x7604, 0x6262, 0x2022, 0x7004, 0x7604, 0x6262, 0x2022, 0x7004,
            0x2102, 0x000B, 0xE000]
    rec = t.bytes(struct.pack('<%dH' % len(code), *code) + struct.pack('<I', cell))
    jump = struct.pack('<3H', 0xD001, 0x402B, 0x0009) + (b'\x09\x00' if TEXT_DRAW % 4 == 0 else b'')
    for i, x in enumerate(jump + struct.pack('<I', rec)):
        t.poke8(TEXT_DRAW + i, x)


def _calls(t, **callees):
    """the callees named are replaced by recorders (name=(signature, returned value)); text_draw too, by the
    recorder above; the rest (side_pos, the string formatting) is run"""
    c = _Calls(t)
    cell = t.words([t.buf(0x6000)])
    c.cell = cell
    if 'text_draw' in callees:
        del callees['text_draw']
        _text_draw_recorder(t, cell)
    for tag, (name, spec) in enumerate(sorted(callees.items()), 2):
        c.replace(_addr(name), spec[0], spec[1], tag, spec[2] if len(spec) > 2 else ())
    return c


L, R = PAD_LEFT, PAD_RIGHT
L0, L1, R0, R1 = (L, 0), (L, 1), (R, 0), (R, 1)      # a repeat bit, and the word of pad_rep it is in
# title_menu's cases, in turn: (cursor, pad_repeat, pad 1 pressed, pad 2 pressed, practice stage)
_menu_cases = itertools.cycle([
    (7, 0, 1, 0, 0), (7, 0, 0, 4, 0), (7, 0, 8, 0x10, 0),                   # EXIT chosen, pressed or not
    (0, 0, 8, 0, 0), (0, 0, 0, 1, 0), (0, 0, 0x10, 0x20, 0), (0, 0, 1, 0xF0, 0),      # ARCADE
    (1, R0, 0, 0, 4), (1, R1, 0, 0, 2), (1, L0, 0, 0, 0), (1, L1, 0, 0, 3), (1, 0, 0, 0, 1),   # PRACTICE
    (1, 0, 1, 0, 2), (1, 0, 0, 1, 3), (1, 0, 0x10, 0x10, 3),
    (2, 0, 1, 0, 0), (2, 0, 8, 0, 0), (3, 0, 0, 2, 0), (3, 0, 0x30, 0, 0), (4, 0, 4, 0, 0), (4, 0, 0x70, 0, 0),
    (5, 0, 0, 1, 0), (5, 0, 8, 0, 0), (6, 0, 2, 0, 0), (6, 0, 0xF0, 0, 0),
])


def title_menu(t):
    cursor, rep, p0, p1, stage = next(_menu_cases)
    r = t.rng
    _menu(t, cursor)
    _pads(t, p0, p1)
    _rep_set(t, rep)
    t.poke8(0x8C174E20, r.randrange(256))
    t.poke8(0x8C174E08, r.randrange(256))
    t.poke8(0x8C174E48, r.randrange(256))
    t.poke8(STAGE + 0x15, r.randrange(256))
    _calls(t, buIsReady=('i', 0), snd_shot_play=('ii', 0), snd_midi_play=('ii', 0), text_draw=None,
           FUN_8c080d20=('p', 0), FUN_8c080dc8=('', 0), FUN_8c080a74=('i', 0), FUN_8c080af4=('', 0),
           FUN_8c080cf8=('p', 0), FUN_8c080d48=('pii', 0))
    return [_work(t, stage=stage, stage_part=r.randrange(256), fade=r.randrange(256),
                  next_mode=r.randrange(256))]


def option_step(t):
    _pads(t, t.rng.choice((0, 0x40, 0x80, 0xC0, 8, 0x41, 0x81)), t.rng.choice((0, 0, 0x40, 0x80, 4)))
    mx = t.rng.choice((7, 8, 1, 3))
    v = t.rng.choice((0, mx, mx, t.u32(0, mx), 0, t.u32(0, 255)))
    return [t.bytes(bytes([v])), mx]


# title_config's cases: (cursor, pad pressed, the setting's value at the start)
_config_cases = itertools.cycle([
    (0, L, 0), (0, R, 1), (0, 8, 1), (1, R, 1), (1, L, 0), (5, L, 0), (5, R, 1), (5, 0x10, 1),
    (2, R, 3), (2, R, 1), (2, L, 0), (2, L, 2), (3, L, 0), (3, L, 2), (3, R, 3), (3, R, 1),
    (4, R, 9), (4, R, 5), (4, L, 1), (6, R, 7), (7, L, 0), (8, R, 8),
    (9, 1, 0), (9, 8, 0), (10, L, 0),
])


def title_config(t):
    cursor, pressed, v = next(_config_cases)
    r = t.rng
    _menu(t, cursor, 3)
    if r.randrange(2):
        _pads(t, pressed, r.choice((0, 0x10)))
    else:
        _pads(t, r.choice((0, 0x10)), pressed)
    t.poke8(BACKUP + 0x10, r.randrange(2))
    t.poke8(BACKUP + 0x11, r.randrange(2))
    t.poke8(BACKUP + 0x12, r.randrange(1, 10))
    t.poke8(BACKUP + 0x13, r.randrange(4))
    t.poke8(BACKUP + 0x14, r.randrange(4))
    t.poke8(BACKUP + 0x15, r.randrange(2))
    for i, mx in enumerate((7, 7, 8)):
        t.poke8(BACKUP + 0x16 + i, r.randrange(mx + 1))
    at = {0: 0x10, 1: 0x11, 5: 0x15, 2: 0x13, 3: 0x14, 4: 0x12, 6: 0x16, 7: 0x17, 8: 0x18}.get(cursor)
    if at is not None:
        t.poke8(BACKUP + at, v)
    _calls(t, text_draw=None, snd_shot_play=('ii', 0), FUN_8c080d20=('p', 0), FUN_8c080d48=('pii', 0),
           FUN_8c07fbac=('', 0))
    return [_work(t)]


def time_split(t):
    r = t.rng
    v = r.choice((0, r.randrange(60), r.randrange(3600), r.randrange(86400), r.randrange(0x100000000),
                  r.randrange(1 << 24), 86400, 3600, 60, 0xFFFFFFFF))
    return [v, t.buf(4), t.buf(4), t.buf(4), t.buf(4)]


def title_bookkeeping(t):
    r = t.rng
    _menu(t, 0, 2)
    games = r.choice((0, 0, 1, 7, r.randrange(1000)))
    t.poke32(BACKUP + 0x3C1C, games)
    t.poke32(BACKUP + 0x3C20, r.choice((0, r.randrange(1 << 24), r.randrange(86400 * 3))))
    t.poke32(BACKUP + 0x3C24, r.randrange(1 << 20))
    t.poke32(BACKUP + 0x3C28, r.randrange(1 << 24))
    t.poke32(BACKUP + 0x3C2C, r.choice((0xFFFFFFFF, 0xFFFFFFFF, r.randrange(1 << 16))))
    for i in range(21):
        t.poke32(BACKUP + 0x3C30 + 4 * i, r.choice((0, r.randrange(100), r.randrange(1 << 20))))
    _calls(t, text_draw=None)
    return [_work(t)]


def crt_quad(t):
    # the four vertices (16 words) given to njDrawPolygon2DExSetData are noted
    _calls(t, njDrawPolygon2DExSetData=('pi', 0, ((0, 16, 0, 4),)))
    return [t.rng.getrandbits(32), t.f(0, 640), t.f(0, 480), t.f(1, 64), t.f(1, 64)]


def title_crt(t):
    t.shallow = True
    return [_work(t)]


# title_sound's cases: (cursor, pad_repeat, pad 1 pressed, file, MIDI/one-shot: 0 first, 1 in the middle, 2 last)
_sound_cases = itertools.cycle([
    (0, L0, 0, 3, 0), (0, L1, 0, 0, 0), (0, R0, 0, 3, 0), (0, R1, 0, 7, 0), (0, 0, 1, 0, 0), (0, 0, 2, 5, 0),
    (0, 0, 0x10, 2, 0), (0, 0, 0x400, 4, 0),
    (1, L0, 0, 1, 1), (1, L1, 0, 6, 0), (1, R0, 0, 6, 1), (1, R1, 0, 6, 2), (1, 0, 4, 5, 1), (1, 0, 8, 5, 2),
    (1, 0, 0x400, 5, 1),
    (2, L1, 0, 6, 1), (2, L0, 0, 4, 0), (2, R1, 0, 4, 1), (2, R0, 0, 6, 2), (2, 0, 1, 7, 1), (2, 0, 8, 7, 2),
    (2, 0, 0x400, 5, 1), (2, 0, 0x407, 7, 0), (3, 0, 0, 3, 0),
])


def title_sound(t):
    r = t.rng
    cursor, rep, p0, f, where = next(_sound_cases)
    _menu(t, cursor, 5)
    _pads(t, p0, r.choice((0, 0x10, 2 if cursor else 0)))
    _rep_set(t, rep)
    entry = struct.unpack('<I', _static(0x8C0DED2C + 4 * f, 4))[0]
    nmidi, nshot = struct.unpack('<HH', _static(entry + 6, 4))
    pick = lambda n: 0 if where == 0 else n - 1 if where == 2 else r.randrange(1, n - 1) if n > 2 else 0
    _calls(t, text_draw=None, sfx_bank_load_q=('pi', 0), snd_stop_all=('', 0), snd_midi_play=('ii', 0),
           snd_shot_play=('ii', 0), FUN_8c080d48=('pii', 0))
    return [_work(t, snd_file=f, snd_midi=pick(nmidi), snd_shot=pick(nshot))]


def title_draw(t):
    t.shallow = True
    r = t.rng
    _menu(t, r.randrange(8), r.choice((0, 1, 2, 3, 4, 5, 6, 7, 7, 7, 8)))
    t.poke32(CREDIT + 12, r.choice((0, 2, 1, 2)))
    t.poke32(CREDIT + 28, r.choice((0, 2, 3)))
    return [_work(t, loaded=r.choice((0, 1)), coin_sound=r.choice((0, 0, 1)), frames=r.choice((0, 0xFFFF, 5)),
                  timer=r.choice((0, 25, 26, 0xFFFF, r.randrange(40))), next_mode=r.randrange(256))]


def mode02_title(t):
    r = t.rng
    t.poke8(0x8C174E20, r.randrange(256))
    t.poke8(0x8C174E40, r.randrange(256))
    t.poke8(0x8C174E4C, r.randrange(256))
    t.poke8(MENU + 10, r.choice((0, 1, 5)))
    c = _Calls(t)
    w = _work(t)
    c.replace(_addr('task_create'), 'ppii', r.choice((0, w, w, w)), 1)
    c.replace(_addr('FUN_8c07fbac'), '', 0, 2)
    c.replace(_addr('fade_set'), 'iiii', 0, 3)
    c.replace(_addr('FUN_8c07fe28'), 'i', 0, 4)
    c.replace(_addr('FUN_8c07f670'), 'pii', 0, 5)
    t.ret = 'r0'
    return []


# score_add's cases: (extend setting, score before, n, the next extend's score)
_score_cases = itertools.cycle([
    (0, 1000, 500, 1500), (1, 1000, 500, 1000), (2, 1999000, 1000, 2000000), (3, 14999000, 999, 15000000),
    (3, 14999000, 1000, 15000000), (3, 20000000, 5, 15000000), (4, 100, 100, 150), (1, 5000000, 5, 0xFFFFFFFF),
    (1, 100, 5, 1000), (2, 100, 5, 106), (1, 0xFFFFFF00, 0x200, 0xFFFFFFF0), (3, 100, 100, 0), (2, 7, 0, 8),
    (2, 7, 1, 8), (1, 0xFFFFFFF0, 15, 0xFFFFFFFF),
])


def score_add(t):
    r = t.rng
    ext, score, n, at = next(_score_cases)
    pl = r.randrange(2) | r.choice((0, 0, 0x100, 0xAB00))
    for i in range(2):
        t.poke32(STAGE + 0x68 + 4 * i, r.randrange(1 << 24))
        t.poke32(STAGE + 0x70 + 4 * i, r.choice((0xFFFFFFFF, r.randrange(1 << 24))))
        t.poke8(STAGE + 2 + i, r.randrange(256))
    t.poke32(STAGE + 0x68 + 4 * (pl & 1), score)
    t.poke32(STAGE + 0x70 + 4 * (pl & 1), at)
    t.poke8(EXTEND, ext)
    c = _Calls(t)
    c.replace(_addr('snd_midi_play'), 'ii', 0, 1)
    return [pl, n]


def players_add_06(t):
    r = t.rng
    for i in range(2):
        t.poke8(STAGE + 6 + i, r.choice((0xFF, 0xFE, 0, r.randrange(256), 0xF0)))
        t.poke8(STAGE + 8 + i, r.choice((0, 1, 2, r.randrange(256))))
    return [r.randrange(2) | r.choice((0, 0, 0x100, 0x5500))]


def players_dec_26(t):
    t.poke8(STAGE + 0x26, t.rng.choice((0, 1, 5, t.rng.randrange(256))))
    return []


def players_hold(t):
    t.shallow = True
    t.poke8(0x8C174E4C, t.rng.randrange(256))
    t.poke8(0x8C1E7D20, t.rng.randrange(256))
    return []


def players_restore(t):
    t.shallow = True
    t.poke8(0x8C174E4C, t.rng.randrange(256))
    t.poke8(0x8C1E7D20, t.rng.choice((0, 1, 2, 3, 0xF0, 0xF1, 0xF2, 0xF3, t.rng.randrange(256))))
    return []
