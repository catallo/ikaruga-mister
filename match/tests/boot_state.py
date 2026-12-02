"""tests for match/src/boot_state.c (tools/difftest.py; match/GUIDE.md says how they are written)"""
import struct

from model import _Calls
from sprite2d import DRAW_CALLS, _record

PLAY_MODE, G_ATTRACT, SND_MUTE = 0x8C174E4C, 0x8C174E48, 0x8C175984
CREDIT_CONF = 0x8C174D78            # NLA_CREDIT_CONF *: +4 a word the coin settings give
PADS = 0x8C174D70                   # pad1_q: two Pad pointers (Pad: +8 held, +0x10 pressed)
STAGE = 0x8C1E7D24                  # stage_state_q (start.h's StagePlay)
MENU = 0x8C1E7D14                   # DAT_8c1e7d14 (start.h's MenuStack): depth, stack[4], now
BACKUP = 0x8C1E4044                 # backup: +0x12 stock, +0x13 difficulty, +0x14 extend, +0x15 control, +0x16 buttons
E10, E1C, E20 = 0x8C174E10, 0x8C174E1C, 0x8C174E20  # the extend, the stock, the practice settings
E44, E50, E54 = 0x8C174E44, 0x8C174E50, 0x8C174E54
DF4, DEC, DF8, DFC = 0x8C174DF4, 0x8C174DEC, 0x8C174DF8, 0x8C174DFC

FADE_SET, SIDE_POS, SPRITE_DRAW_POS = 0x8C07A3FC, 0x8C07CB64, 0x8C07C5F0
CREDIT_ENOUGH, SND_MIDI_PLAY, SND_SHOT_PLAY = 0x8C0801BC, 0x8C07DD44, 0x8C07E1B0
PLAYER_INIT = 0x8C080FD8

def _rand_bytes(t, n):
    return bytes(t.rng.randrange(256) for _ in range(n))


def _pads(t, start=None, keys=(0, 0x10, 0x10, 0x20, 0x20, 0x30, 0x1000, 0x08),
          held=(0, 0, 0, 0, 0, 0x40, 0xC0, 0x01)):
    """pad1_q's two pads: the held (+8) and pressed (+0x10) buttons; start: a (pad1, pad2) pressed pair or None"""
    r = t.rng
    for i in range(2):
        pad = t.buf(0x34)
        t.poke32(PADS + 4 * i, pad)
        hold = r.choice(held)
        if start is not None:
            pressed = start[i]
        else:
            pressed = r.choice(keys)
        t.poke32(pad + 8, hold)
        t.poke32(pad + 0x10, pressed)


def _fields(t, n, *fields):
    """n random bytes with the given (offset, format, value) fields set"""
    b = bytearray(_rand_bytes(t, n))
    for off, fmt, value in fields:
        struct.pack_into(fmt, b, off, value)
    return t.bytes(bytes(b))


def attract_on(t):
    """the scene after a game's end: the NAOMI coin settings' word at +4 is the test's (zero or not: the sound's
    mute is set only when it is not)"""
    r = t.rng
    t.poke8(PLAY_MODE, r.randrange(256))
    t.poke8(G_ATTRACT, r.choice((0, 1)))
    t.poke8(STAGE + 0x29, r.randrange(256))
    t.poke8(SND_MUTE, r.choice((0, 1)))
    t.poke32(CREDIT_CONF, t.words([r.getrandbits(32), r.choice((0, 0, 1, 0x80000000)), 0, 0]))
    return []


def stage_marks_reset(t):
    for i in range(6):
        t.poke8(STAGE + 0x1C + i, t.rng.randrange(256))
    return []


def player_join(t):
    """the player's ship set up (player_init, shallow: its argument noted) and the backup's settings copied"""
    r = t.rng
    c = _Calls(t)
    c.replace(PLAYER_INIT, 'i', 0, 1)
    for i in range(0x15, 0x19):
        t.poke8(BACKUP + i, r.randrange(256))
    for i in range(2):
        t.poke8(DF4 + i, r.randrange(256))
        t.poke32(DEC + 4 * i, r.getrandbits(32))
    t.poke8(STAGE + 0x1B, r.randrange(256))
    return [r.randrange(2)]


def settings_draw(t):
    """the four lines: the backup's stock, difficulty and extend settings (each of the four extends, each of the
    four difficulties), sprintf and text_draw run deep (the drawing is the recorders' of sprite2d)"""
    r = t.rng
    t.poke8(BACKUP + 0x12, r.randrange(1, 10))
    t.poke8(BACKUP + 0x13, r.randrange(4))
    t.poke8(BACKUP + 0x14, r.randrange(4))
    _record(t, DRAW_CALLS)
    return []


def title_fade_draw(t):
    """the fade (the darkness now moves towards the fade by 10 a frame, or to it), the fade_set, the logo's
    position (side_pos's out given) and its sprite, and the settings: all the fade's ways over the 25 calls"""
    r = t.rng
    now = r.choice((0, 255, r.randrange(256), r.randrange(256)))
    fade = r.choice((now, min(255, now + r.randint(1, 10)), max(0, now - r.randint(1, 10)), r.randrange(256),
                     255, 0, min(255, now + 10), max(0, now - 10), min(255, now + 11), max(0, now - 11),
                     min(255, now + 9), max(0, now - 9)))
    w = _fields(t, 0x1C, (0, 'B', r.choice((1, 1, 1, 1, 0))), (6, 'B', fade), (0x18, 'B', now))
    c = _Calls(t)
    c.replace(FADE_SET, 'cccc', 0, 1)
    c.replace(SIDE_POS, 'i-ff', 0, 2, put=((1, [struct.unpack('<I', struct.pack('<f', r.uniform(0, 640)))[0],
                                                  struct.unpack('<I', struct.pack('<f', r.uniform(0, 480)))[0]]),))
    c.replace(SPRITE_DRAW_POS, 'ii-i', 0, 3, mem=((2, 3, 0, 4),))
    _record(t, DRAW_CALLS)
    return [w]


def menu_push(t):
    r = t.rng
    t.poke8(MENU, r.randrange(4))
    for i in range(9):
        t.poke8(MENU + 1 + i, r.randrange(256))
    return []


def menu_pop(t):
    r = t.rng
    t.poke8(MENU, r.randrange(1, 5))
    for i in range(9):
        t.poke8(MENU + 1 + i, r.randrange(256))
    return []


def menu_cursor(t):
    """the cursor from the pads: up (0x10) and down (0x20), each at lo or hi and on each side; a held 0xC0 stops
    it; the sound a shot (shallow, its arguments noted)"""
    r = t.rng
    c = _Calls(t)
    c.replace(SND_SHOT_PLAY, 'pi', 0, 1)
    _pads(t, keys=(0x10, 0x20, 0x20, 0x30, 0x10, 0), held=(0, 0, 0, 0, 0, 0x40))
    t.poke8(MENU + 9, r.randrange(10))
    t.poke8(MENU + 10, r.randrange(10))
    lo = r.randrange(6)
    hi = r.randrange(lo, 10) if r.randrange(2) else r.randrange(10)
    return [t.u32(0, 0xFFFFFFFF), lo, hi]


def game_reset(t):
    r = t.rng
    t.poke8(E20, r.choice((0, 1)))
    t.poke8(E50, r.randrange(256))
    t.poke8(E54, r.randrange(256))
    t.poke8(DFC, r.randrange(256))
    t.poke32(DF8, r.getrandbits(32))
    for i in range(0x28):
        t.poke8(STAGE + i, r.randrange(256))
    return []


# the title's switch on DAT_8c174e44 % 3 has no case for anything but 0, 1 and 2 (a byte's remainder by 3, the
# count being unsigned), so the last compare-and-branch of it (8C080EF0, 8C080EF2) cannot run
UNREACHED = {'title_start_input': 'the count is a byte and the switch takes its remainder by 3: 0, 1 or 2, the '
                                  'three cases; the last branch (8C080EF0 to 8C080EF2) is for no remainder, '
                                  'so it cannot run'}


def title_start_input(t):
    """the title's menu state 0: a Start (pad 1, else pad 2) with a credit starts the game; without one the
    timer counts, and past 900 frames (no coin sound yet) the attract's demo: its next mode by the demos' count"""
    r = t.rng
    start = r.choice(((0, 0), (0, 0), (0, 0), (8, 0), (0, 8), (8, 8), (0x10, 0), (1, 0), (0, 1), (0, 0x09), (0x18, 0)))
    _pads(t, start=start)
    c = _Calls(t)
    c.replace(CREDIT_ENOUGH, 'c', r.choice((0, 1)), 1)
    c.replace(SND_MIDI_PLAY, 'pi', 0, 2)
    t.poke8(E44, r.choice((2, 5, 254, 253, 1, 0, r.randrange(256))))      # the count, then its next by 1
    t.poke8(STAGE + 0x15, r.randrange(256))
    w = _fields(t, 0x1C, (0, 'B', 1), (4, 'H', r.choice((0, 1, 899, 900, 901, 950, r.randrange(1000)))),
                (8, 'B', r.choice((0, 0, 0, 1))), (7, 'B', r.randrange(256)))
    return [w]


def player_stats_clear(t):
    """a player's stats: the score, chains and counts (the stage's +0x5C to +0x108: the records too), random"""
    r = t.rng
    for i in range(0x108 - 0x5C):
        t.poke8(STAGE + 0x5C + i, r.randrange(256))
    return [r.randrange(3)]


def player_init(t):
    """a player's ship set up: the play_mode bit (for -95, none), the stats cleared, the score from the stage's
    unk_06 (at most 9), the extend setting's next score (0 to 3), the stock, the power and chains cleared"""
    r = t.rng
    t.poke8(PLAY_MODE, r.randrange(256))
    t.poke8(E10, r.choice((0, 1, 2, 3, 4, r.randrange(4, 256))))
    t.poke8(E1C, r.randrange(1, 10))
    for i in range(3):
        t.poke8(STAGE + 6 + i, r.choice((r.randrange(10), r.randrange(10, 256))))
    return [r.choice((0, 1, 2, -95))]
