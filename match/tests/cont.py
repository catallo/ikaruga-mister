"""tests for match/src/cont.c (tools/difftest.py; match/GUIDE.md says how they are written)"""
import itertools
import struct

from common import ARENA, TASK_LISTS, _tasks
from model import _Calls

STAGE = 0x8C1E7D24
CONTINUES, TIMER, UNK18, UNK08, UNK24, FLAGS, SHIPS = (STAGE + 0x22, STAGE + 0x23, STAGE + 0x18, STAGE + 0x08,
                                                    STAGE + 0x24, STAGE + 0x26, 0x8C1E7E88)
PADS, P1_STATE = 0x8C174D70, 0x8C174D8C
G_FRAME, G_MODE_PREV, PAUSE_END = 0x8C174E00, 0x8C174E24, 0x8C174E30
E20, E4C, E54, E34, E38 = 0x8C174E20, 0x8C174E4C, 0x8C174E54, 0x8C174E34, 0x8C174E38
TASK_CREATE, TASK_END = 0x8C079314, 0x8C079474
FADE_START, FADE_STOP, SND_STOP, SND_MIDI = 0x8C07A788, 0x8C07A81C, 0x8C07E450, 0x8C07DD44
BACKUP_TIME, BACKUP_GAME = 0x8C07FC40, 0x8C07FC98
CREDIT, PLAYERS_ADD, F_A74, F_A20 = 0x8C0801BC, 0x8C0825DC, 0x8C080A74, 0x8C080A20
SPRITE_DRAW, TEXT_DRAW = 0x8C07C5F0, 0x8C07C8D4

UNREACHED = {
    'continue_prompt': 'the player is 0 or 1 (the two pads): the default of the test "player == 1" (8C083DB4), '
                       'which only a player 2 would take',
    'continue_player_draw': 'continue_prompt gives 0, 1 or 2 only: the default of the switch on its result (8C083FB8)',
}

SIGS = {'FUN_8c080a20': '', 'FUN_8c080a74': 'i', 'sprite_draw_pos': 'iib20i'}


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


def _calls(t, *specs):
    """callees replaced by recorders: specs are (address, sig, returned value, mem); text_draw by its own"""
    c = _Calls(t)
    cell = t.words([t.buf(0x6000)])
    c.cell = cell
    _text_draw_recorder(t, cell)
    for tag, (addr, sig, ret, mem) in enumerate(specs, 2):
        c.replace(addr, sig, ret, tag, mem)
    return c


def _work(t, body):
    """a task's work (with its 0x18-byte header before it), the bytes given; returns its address"""
    return t.bytes(bytes(0x18) + body) + 0x18


def _pads(t, pressed0, pressed1):
    """the two pads, pressed (+0x10) where pad1_q points"""
    for i, v in enumerate((pressed0, pressed1)):
        a = t.buf(0x34)
        struct.pack_into('<I', t.mem, a - ARENA + 0x10, v)
        t.poke32(PADS + 4 * i, a)


def _ships(t, states):
    for i, st in enumerate(states):
        ship = t.buf(0x6C)
        t.mem[ship - ARENA + 3] = st
        t.poke32(SHIPS + 4 * i, ship)


# the continue prompt's cases, in turn: (player, g_frame, pressed 1, pressed 2, credit, player state, no joining,
# stage flag [unk_18], ships' states, continues, timer, flag[3] (screen), flag[4], playing (8C174E4C))
PROMPT = [
    (0, 0x00, 0, 0, 0, 0, 0, 0, (4, 4), 3, 0x20, 0, 0, 0),       # Continue? n, nothing pressed
    (0, 0x40, 0, 0, 0, 0, 0, 0, (4, 4), 3, 0x20, 0, 0, 0),       # INSERT COIN(S)
    (1, 0x41, 0, 0, 0, 1, 0, 0, (4, 4), 3, 0x20, 0, 0, 0),       # INSERT MORE COIN(S), player 2
    (0, 0x50, 0, 0, 0, 2, 0, 0, (4, 4), 3, 0x20, 0, 0, 0),       # PRESS START
    (0, 0x10, 8, 0, 1, 0, 0, 0, (4, 4), 3, 0x20, 0, 0, 0),       # Start with a credit: continues
    (1, 0x10, 0, 8, 0, 0, 0, 0, (4, 4), 3, 0x20, 0, 0, 0),       # Start, no credit
    (0, 0x05, 0, 0, 0, 0, 1, 0, (4, 4), 3, 0x20, 0, 0, 0),       # no joining: PLEASE WAIT
    (1, 0x25, 0, 0, 0, 0, 1, 0, (4, 4), 3, 0x20, 0, 0, 0),       # no joining, not on the frame
    (0, 0x10, 0, 0, 0, 0, 0, 1, (4, 4), 3, 0x20, 0, 0, 0),       # the stage's ships out: draws
    (0, 0x10, 0, 0, 0, 0, 0, 1, (0, 4), 3, 0x20, 0, 0, 0),       # a ship in: draws only on the 0x80 half
    (0, 0x90, 0, 0, 0, 0, 0, 1, (0, 4), 3, 0x20, 0, 0, 0),
    (0, 0x10, 0, 0, 0, 0, 0, 0, (4, 4), 0, 0, 0, 0, 0),          # counted out: 1
    (1, 0x20, 2, 0, 0, 0, 0, 0, (4, 4), 0, 0x50, 0, 0, 0),       # timer under 0x78, button: 0 then 1
    (0, 0x20, 2, 0, 0, 0, 0, 0, (4, 4), 0, 0x78, 0, 0, 0),       # timer at 0x78: kept
    (0, 0x20, 4, 0, 0, 0, 0, 0, (4, 4), 0, 0x80, 0, 0, 0),       # timer over 0x78: kept
    (0, 0x20, 0, 0, 0, 0, 0, 0, (4, 4), 0, 0x01, 0, 0, 0),       # one frame left
    (0, 0x20, 2, 0, 1, 0, 0, 0, (4, 4), 0, 0x30, 0, 0, 0),       # a button with a credit: continues
    (1, 0x3F, 0, 0, 0, 1, 0, 0, (4, 4), 9, 0x7F, 0, 0, 0),
    (0, 0x00, 0, 0, 0, 0, 0, 0, (4, 4), 0, 0, 0, 0, 0),
    (0, 0x50, 0, 0, 0, 3, 0, 0, (4, 4), 3, 0x20, 0, 0, 0),       # a player state the game never sets
    (0, 0x10, 0, 0, 0, 0, 0, 0, (4, 4), 0, 0, 0, 0, 1),          # counted out, the game still in: begin 1
    (1, 0x10, 0, 0, 0, 0, 0, 0, (4, 4), 0, 0, 0, 1, 0),          # counted out, a flag set: begin 1
    (1, 0x10, 0, 0, 0, 0, 0, 0, (4, 4), 0, 0, 1, 0, 0),          # counted out, the screen on: begin 0
    (0, 0x10, 0, 0, 0, 0, 0, 0, (4, 4), 0, 0, 0, 0, 0),          # counted out: the game over starts
]
_prompt_cases = itertools.cycle(PROMPT)


def _prompt_setup(t, case, press=None):
    """the memory a case needs: the pads, the frame, the stage's flags and counts, the ships, the credit"""
    pl, g, p1, p2, credit, pstate, nojoin, unk18, ships, cont, timer, f3, f4, playing = case
    _pads(t, p1, p2)
    t.poke32(G_FRAME, g)
    for i in range(2):
        t.poke32(P1_STATE + 16 * i, pstate if i == pl else t.rng.choice((0, 1, 2)))
    for i in range(20):
        t.poke8(FLAGS + i, 0)
    t.poke8(FLAGS + 2, nojoin)
    t.poke8(FLAGS + 3, f3)
    t.poke8(FLAGS + 4, f4)
    t.poke8(UNK18, unk18)
    t.poke8(CONTINUES, cont)
    t.poke8(TIMER, timer)
    t.poke8(E4C, playing)
    for i in range(2):
        t.poke8(UNK24 + i, t.rng.choice((0, 0x7F)))
        t.poke8(UNK08 + i, t.rng.choice((0, 1)))
    t.poke8(FLAGS + 1, t.rng.randrange(256))
    _ships(t, ships)
    return credit


# game_over_draw's cases, in turn: (state, frames, alpha, DAT_8c174e20: 0 the ranking, else the title)
GO_CASES = itertools.cycle([
    (0, 0, 0, 0), (0, 0xB3, 0xFF, 1), (0, 0xB4, 3, 0), (0, 0xB5, 0x80, 1), (0, 200, 0xFD, 0),
    (1, 0, 6, 0), (1, 0x3C, 6, 1), (1, 0x3D, 0x80, 0), (1, 0x78, 0xF0, 1), (1, 0x79, 5, 0),
    (1, 0x7A, 0xFF, 1), (1, 9, 3, 0), (2, 5, 5, 0), (1, 0x3D, 0x20, 0), (1, 0x60, 0x20, 1),
])


def game_over_draw(t):
    state, frames, alpha, e20 = next(GO_CASES)
    t.poke8(E20, e20)
    a = _tasks(t, 1)[0]                     # a task on list 7 (beyond the seven lists): the routine must not touch it
    t.poke32(TASK_LISTS + 56, a)
    t.poke32(TASK_LISTS + 60, a)
    _calls(t, (SPRITE_DRAW, 'ii-i', 0, ((2, 3, 0, 4),)), (F_A20, '', 0, ()))
    return [_work(t, bytes([state, alpha]) + struct.pack('<H', frames))]


def game_over_begin(t):
    r = t.rng
    t.poke8(FLAGS + 3, r.choice((0, 0, 0, 1)))
    t.poke8(FLAGS + 2, r.choice((0, 0, 0, 1)))
    t.poke8(FLAGS + 4, r.choice((0, 0, 0, 1)))
    t.poke8(FLAGS + 5, r.choice((0, 0, 1)))
    t.poke8(E4C, r.choice((0, 0, 0, 1)))
    t.poke8(E54, r.randrange(256))
    t.poke8(E34, r.randrange(256))
    t.poke8(E38, r.choice((0, 1)))
    _calls(t, (FADE_STOP, '', 0, ()), (FADE_START, 'iiiii', 0, ()), (SND_STOP, '', 0, ()),
           (SND_MIDI, 'pi', 0, ()), (BACKUP_TIME, '', 0, ()))
    t.ret = 'r0'
    return []


def continue_prompt(t):
    case = next(_prompt_cases)
    pl = case[0]
    credit = _prompt_setup(t, case)
    _calls(t, (CREDIT, 'i', credit, ()))
    t.ret = 'r0'
    return [_work(t, bytes([pl, 0, 1]) + bytes(3))]


def _prompt_draw_setup(t, state_cycle):
    """the continue prompt's task for continue_player_draw: the case's memory; the callees' records"""
    case = next(_prompt_cases)
    credit = _prompt_setup(t, case)
    _calls(t, (CREDIT, 'i', credit, ()),
           (BACKUP_GAME, 'i', 0, ()), (SND_MIDI, 'pi', 0, ()),
           (PLAYERS_ADD, 'i', 0, ()), (F_A74, 'i', 0, ()),
           (FADE_START, 'iiiii', 0, ()), (FADE_STOP, '', 0, ()), (BACKUP_TIME, '', 0, ()))
    return case


def continue_player_draw(t):
    case = _prompt_draw_setup(t, None)
    return [_work(t, bytes([case[0], 0, 1]) + bytes(3))]


def continue_player_end(t):
    r = t.rng
    t.poke8(E54, r.randrange(256))
    _calls(t, (BACKUP_GAME, 'i', 0, ()))
    return [_work(t, bytes([r.randrange(2), 0, r.choice((0, 1, 2))]) + bytes(3))]


def continue_player_create(t):
    r = t.rng
    pl = r.choice((0, 1, 0, 1, -1, -2, 1))
    t.poke8(G_MODE_PREV, r.choice((12, 6, 7, 12)))
    t.poke8(FLAGS + 1, r.randrange(256))
    _calls(t)
    return [pl]
