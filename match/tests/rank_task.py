"""tests for match/src/rank_task.c (tools/difftest.py; match/GUIDE.md says how they are written)"""
import itertools
import struct

from common import ARENA
from model import _Calls

PADS, REP = 0x8C174D70, 0x8C1E7D0C
PAD_REPEAT, SND_MIDI, SND_SHOT = 0x8C07FE10, 0x8C07DD44, 0x8C07E1B0
NAME_FINISH, NAME_BACK, NAME_NEXT, NAME_INPUT = 0x8C084F8C, 0x8C084EE4, 0x8C084F2C, 0x8C084FCC
RANK_DRAW, PAD_INIT, CONT_CREATE, TASK_END = 0x8C08493C, 0x8C07FE28, 0x8C0840F4, 0x8C079474
TASK_CREATE = 0x8C079314
G_FRAME, G_MODE_PREV = 0x8C174E00, 0x8C174E24
STAGE = 0x8C1E7D24
FLAGS2, FLAGS7, UNK17, UNK18 = STAGE + 0x28, STAGE + 0x2D, STAGE + 0x17, STAGE + 0x18
E34 = 0x8C174E34

SIGS = {
    'pad_repeat_frame': '', 'snd_midi_play': 'pi', 'name_finish': 'p', 'name_back': 'p', 'name_next': 'p',
    'rank_draw': 'pi', 'name_input': 'p', 'pad_repeat_init': 'i', 'continue_player_create': 'i',
    'task_end': 'p', 'task_create': 'ppii>p', 'score_both': '', 'rank_check': 'i>i', 'score_record_stage': 'i',
    'rank_start': 'i', 'name_char': 'i>i',
}

UNREACHED = {}


def _calls(t, *specs):
    """the callees replaced by recorders, in both runs: (address, sig, returned value, mem, put)"""
    c = _Calls(t)
    for tag, spec in enumerate(specs, 2):
        addr, sig, ret = spec[:3]
        mem = spec[3] if len(spec) > 3 else ()
        put = spec[4] if len(spec) > 4 else ()
        c.replace(addr, sig, ret, tag, mem, put)
    return c


def _pads(t, pressed):
    for i in range(2):
        a = t.buf(0x34)
        struct.pack_into('<I', t.mem, a - ARENA + 0x10, pressed[i])
        t.poke32(PADS + 4 * i, a)


def _work(t, pl, cursor, letter, blink, name, state=1, timer=0, frames=0):
    """a name entry's work (NameWork, rank.h): the state, frames, timer, letter, blink, cursor, name, NUL"""
    w = bytearray(0x18)
    w[0] = state
    struct.pack_into('<H', w, 4, frames)
    struct.pack_into('<H', w, 6, timer)
    w[2] = pl
    w[8] = letter
    w[9] = blink
    w[10] = cursor
    w[11:14] = name
    return t.bytes(bytes(w)) + 0


# name_input's cases, in turn: (player, cursor, pressed buttons (& 7), repeat bits (0x40 left, 0x80 right), letter,
# blink) -- the ones of entry.py's test (the draft), which covers each branch
_INPUT = itertools.cycle([
    (0, 0, 0, 0x40, 0x41, 0), (0, 1, 0, 0x80, 0x6E, 0), (1, 2, 0, 0x40, 0x41, 1), (0, 0, 0, 0x80, 0x6E, 0),
    (1, 1, 0, 0xC0, 0x50, 0), (0, 2, 0, 0, 0x50, 0), (0, 3, 0, 0xC0, 0x6C, 0), (1, 3, 0, 0x80, 0x6C, 1),
    (0, 3, 0, 0, 0x6C, 0), (0, 0, 2, 0, 0x6E, 0), (1, 1, 1, 0, 0x6D, 0), (0, 2, 4, 0, 0x50, 0),
    (0, 2, 2, 0, 0x50, 0), (1, 0, 2, 0, 0x50, 1), (0, 3, 2, 0, 0x6E, 0), (0, 3, 2, 0, 0x50, 1),
    (1, 3, 6, 0, 0x6C, 0), (0, 1, 2, 0, 0x6C, 0), (0, 3, 1, 0, 0x41, 0), (1, 0, 0, 0, 0x6E, 0),
])


def name_input(t):
    pl, cursor, pressed, rep, letter, blink = next(_INPUT)
    r = t.rng
    _pads(t, (pressed if pl == 0 else r.choice((0, 0)), pressed if pl == 1 else r.choice((0, 0))))
    for i in range(2):
        t.poke32(REP + 4 * i, rep if i == pl else 0)
    _calls(t, (PAD_REPEAT, '', 0), (SND_MIDI, 'pi', 0), (NAME_FINISH, 'p', 0), (NAME_BACK, 'p', 0),
           (NAME_NEXT, 'p', 0))
    name = bytes(r.choice(b'ABCXYZ 19!') for _ in range(3))
    return [_work(t, pl, cursor, letter, blink, name)]


# the ranking task's states in turn: (state, timer, frames, g_mode_prev, g_frame, player)
_TASK = itertools.cycle([
    (0, 0, 0, 6, 0, 0), (1, 0x744, 0, 6, 0, 1), (1, 0x745, 0, 6, 2, 0), (1, 0x10, 0, 12, 1, 1),
    (2, 0, 90, 6, 2, 0), (2, 0, 91, 12, 0, 1), (2, 0, 3, 6, 2, 0), (3, 0, 0, 6, 0, 1),
    (4, 0, 0, 6, 0, 0), (5, 0, 0, 6, 0, 0), (2, 0, 0, 6, 0, 1), (1, 0x300, 0, 6, 0, 0),
    (2, 0, 91, 6, 1, 1),
])


def rank_task(t):
    state, timer, frames, gmp, gf, pl = next(_TASK)
    r = t.rng
    t.poke8(G_MODE_PREV, gmp)
    t.poke32(G_FRAME, gf)
    t.poke8(FLAGS2 + 1, r.randrange(256))     # flags[3] (8C1E7D4D): not to be changed
    t.poke8(FLAGS2, r.randrange(256))
    _calls(t, (NAME_INPUT, 'p', 0), (NAME_FINISH, 'p', 0), (RANK_DRAW, 'pi', 0), (PAD_INIT, 'i', 0),
           (CONT_CREATE, 'i', 0), (TASK_END, 'p', 0))
    # the name starts as letters, not spaces: state 0 must write its own spaces, and a missing one shows
    w = _work(t, pl, r.randrange(4), 0x41, 1, bytes(r.randrange(0x41, 0x5B) for _ in range(3)), state=state,
              timer=timer, frames=frames)
    return [w]


def rank_start(t):
    r = t.rng
    t.poke8(FLAGS2, r.choice((0, 1, 2)))
    ret = t.buf(0x20) if r.random() < 0.6 else 0
    _calls(t, (TASK_CREATE, 'ppii', ret))
    return [r.randrange(2)]


def stage_rank_end(t):
    r = t.rng
    pl = r.randrange(2)
    t.poke8(FLAGS7, r.choice((0, 0, 1)))
    t.poke8(UNK17, r.choice((0, 0, 1)))
    t.poke8(UNK18, r.choice((0, 1)))
    t.poke8(FLAGS2, r.choice((0, 0, 1)))
    t.poke8(E34, r.choice((0, 2)))
    t.poke8(G_MODE_PREV, r.choice((6, 9, 12)))
    for p in range(2):
        t.poke32(0x8C1E7D8C + 4 * p, r.randrange(0, 1 << 20))
    for i in range(3 * 6 * 8):
        t.poke8(0x8C1E7D9C + i, r.randrange(256))
    for k in range(6):
        t.poke8(0x8C1E7D40 + k, 0xFF)
    for s in range(3):
        for b in range(12):
            for e in range(20):
                v = r.randrange(0, 1 << 24)
                for j in range(4):
                    t.poke8(0x8C1E4060 + s * 0xF00 + b * 0x140 + e * 16 + j, (v >> (8 * j)) & 0xFF)
    _calls(t, (CONT_CREATE, 'i', 0), (TASK_CREATE, 'ppii', t.buf(0x20) if r.random() < 0.5 else 0))
    return [pl]
