"""tests for match/src/pause.c (tools/difftest.py; match/GUIDE.md says how they are written)"""
import itertools
import struct

from common import ARENA, _tasks

PADS, E4C, E38, E20, E2C = 0x8C174D70, 0x8C174E4C, 0x8C174E38, 0x8C174E20, 0x8C174E2C
G_MODE, G_MODE_PREV, PAUSE_END = 0x8C174E28, 0x8C174E24, 0x8C174E30
STR_BASE = 0x8C0E018C
SND_STOP = 0x8C07E450
STAGE = 0x8C1E7D24

SIGS = {
    'snd_stop_all': '', 'backup_add_time': '', 'backup_add_game': 'i', 'menu_reset': '',
    'FUN_8c080a20': '', 'FUN_8c080a74': 'i', 'draw_blend': 'i', 'pad_repeat_init': 'i',
    'njDrawPolygon2DExStart': 'i', 'njDrawPolygon2DExSetData': 'pi', 'njDrawPolygon2DExEnd': '',
    'text_draw': 'ipb12i', 'task_create': 'ppii>p',
    'pause_press': 'pi', 'pause_init': 'p', 'pause_text': 'pff',
}

UNREACHED = {
    'pause_menu': 'the item is a byte of 0 to 2 (as the menu makes it): the (float) of item * 2 + 17 is never '
                  'negative, so the unsigned fix-up of the conversion (8C085A32) never runs',
}

_STRINGS = [0xB3, 0xB6, 0xB9, 0xBB, 0xCC, 0xDB, 0xE4]


def _pads(t, pressed, released):
    """the two pads: pressed (+0x10) and released (+0x14) where pad1_q points"""
    for i in range(2):
        a = t.buf(0x34)
        struct.pack_into('<II', t.mem, a - ARENA + 0x10, pressed[i], released[i])
        t.poke32(PADS + 4 * i, a)


def _buttons(r):
    """a frame's buttons: none, or some of the game's (1-3 the buttons, 0x10 up, 0x20 down, 0x30 both, 8 Start)"""
    return r.choice((0, 0, 1, 2, 4, 7, 8, 0x10, 0x20, 0x30, 0x18, 0x28, 0x11, 0x21, 0x31, 0x38))


def _menu(t, pl_bits, practice, playing):
    r = t.rng
    t.poke8(E4C, playing)
    t.poke8(E38, pl_bits)
    t.poke8(E20, practice)
    t.poke8(G_MODE_PREV, r.choice((6, 7, 8, 9, 10)))
    t.poke8(STAGE + 0x15, r.randrange(1, 9))


def pause_init(t):
    return [t.buf(8)]


# the presses' cases, in turn: (E38 bits, seen of each player, pressed of each, released of each, player)
_PRESS = itertools.cycle([
    (1, 0, 0, 0, 0, 0, 0, 0), (1, 0, 0, 8, 0, 8, 0, 0), (1, 1, 0, 8, 0, 0, 0, 0), (1, 1, 0, 0, 0, 0, 0, 0),
    (2, 0, 1, 0, 8, 0, 8, 0), (2, 0, 1, 0, 0, 0, 0, 0), (2, 1, 0, 0, 8, 0, 0, 0), (2, 1, 1, 0, 8, 0, 0, 0),
    (3, 1, 0, 8, 8, 0, 0, 1), (3, 0, 0, 0, 0, 8, 8, 0), (0, 1, 1, 8, 8, 0, 0, 0), (1, 1, 1, 8, 0, 0, 0, 0),
    (3, 1, 1, 0, 8, 8, 0, 1), (2, 1, 1, 0, 0, 0, 8, 1),
])


def pause_press(t):
    c = next(_PRESS)
    e38, s0, s1, p0, p1, r0, r1, pl = c
    seen = t.buf(2)
    t.mem[seen - ARENA:seen - ARENA + 2] = bytes((s0, s1))
    t.poke8(E38, e38)
    _pads(t, (p0, p1), (r0, r1))
    return [seen, pl]


def pause_text(t):
    r = t.rng
    t.ret = None
    t.shallow = True
    return [STR_BASE + r.choice(_STRINGS), t.f(-10, 40), t.f(-10, 40)]


def pause_menu_create(t):
    t.shallow = True
    return []


# the menu's cases, in turn: (E38 bits, practice, E4C (playing; bits 1, 2: the player's game ended), the item,
# on, frames, pressed of each player, released of each player)
_MENU = itertools.cycle([
    (0, 0, 1, 0, 1, 0, 0, 0, 0, 0), (1, 0, 1, 0, 1, 0, 0, 0, 0, 0), (1, 0, 1, 0, 0, 0, 1, 0, 0, 0),
    (1, 0, 1, 0, 1, 0, 0x30, 0, 0, 0), (1, 0, 1, 1, 1, 0, 0x6, 0, 0, 0), (1, 0, 1, 0, 1, 30, 4, 0, 0, 0),
    (2, 0, 3, 0, 1, 40, 0, 0x30, 0, 0), (2, 0, 1, 1, 1, 40, 0, 0x36, 0, 0), (1, 0, 1, 2, 1, 0, 0, 0, 0, 0), (1, 1, 1, 3, 1, 0, 0, 0, 0, 0), (1, 1, 1, 0, 1, 0, 0x20, 0, 0, 0),
    (1, 1, 1, 1, 1, 0, 0x10, 0, 0, 0), (1, 1, 1, 0, 1, 0, 0x10, 0, 0, 0), (1, 1, 1, 2, 1, 0, 0x20, 0, 0, 0),
    (1, 1, 1, 1, 1, 0, 0x6, 0, 0, 0), (1, 1, 3, 1, 1, 0, 4, 0, 0, 0), (2, 1, 2, 2, 1, 0, 6, 0, 0, 0),
    (1, 1, 1, 2, 1, 0, 0x6, 0, 0, 0), (1, 1, 1, 0, 1, 0, 6, 0, 0, 0), (1, 0, 1, 1, 0, 0, 0, 0, 0, 0),
    (1, 0, 1, 0, 1, 24, 0, 0, 0, 0), (3, 0, 1, 0, 1, 7, 0, 0, 0, 0), (1, 0, 0, 0, 1, 0, 0, 0, 0, 0),
    (1, 0, 2, 0, 1, 31, 0, 0, 0, 0), (2, 1, 1, 0, 1, 15, 0, 0, 0, 0), (1, 1, 1, 0, 1, 8, 0, 0, 0, 0),
    (1, 0, 1, 1, 1, 0, 0x30, 0, 0, 0), (2, 0, 1, 0, 1, 0, 0x38, 0x38, 0, 0),
])


def pause_menu(t):
    e38, practice, e4c, item, on, frames, p0, p1, r0, r1 = next(_MENU)
    t.shallow = True
    t.ret = None
    w = t.buf(8)
    t.mem[w - ARENA:w - ARENA + 8] = bytes([t.rng.choice((0, 1)), t.rng.choice((0, 1)), on, item, 0, 0, 0, 0])
    struct.pack_into('<I', t.mem, w - ARENA + 4, frames)
    _menu(t, e38, practice, e4c)
    _pads(t, (p0, p1), (r0, r1))
    return [w]
