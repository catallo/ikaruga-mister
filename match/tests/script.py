"""tests for match/src/script.c (tools/difftest.py; match/GUIDE.md says how they are written)"""
import struct

from common import ARENA
from model import _Calls        # callees replaced by recorders that note their arguments and return a chosen value

STAGE, SHIPS, CAM, PLAYS = 0x8C1E7D24, 0x8C1E7E88, 0x8C1E7E90, 0x8C1E7D20
FLAGS, POS, SPEED, SPEED_TO, ACCEL = STAGE + 0x26, STAGE + 0x40, STAGE + 0x44, STAGE + 0x48, STAGE + 0x4C
PADS, CREDIT_D7C, END_TITLE = 0x8C174D70, 0x8C174D7C, 0x8C174E20
MODE_PREV, MODE, PAUSE_END, FLAGS_E34, COUNT_STOP = 0x8C174E24, 0x8C174E28, 0x8C174E30, 0x8C174E34, 0x8C174E38
PAUSED, ATTRACT, PLAYING, E50, E54, LONG_175098 = 0x8C174E3C, 0x8C174E48, 0x8C174E4C, 0x8C174E50, 0x8C174E54, 0x8C175098
DRAW_COLOR_A = 0x8C0DD998

TASK_CREATE, PATH_EVAL, FADE_SET, FADE_START = 0x8C079314, 0x8C079E80, 0x8C07A3FC, 0x8C07A788
MIDI_PLAY, SHOT_PLAY, STOP_ALL, TEXT_DRAW = 0x8C07DD44, 0x8C07E1B0, 0x8C07E450, 0x8C07C8D4
SCORE_ADD, F_2624, F_2644, F_9C7C, F_01BC, F_25DC, F_0A74, F_0370 = (
    0x8C082514, 0x8C082624, 0x8C082644, 0x8C089C7C, 0x8C0801BC, 0x8C0825DC, 0x8C080A74, 0x8C080370)
POPUP_CREATE, SCRIPT_RUN = 0x8C082AF8, 0x8C08337C
F_0740, F_ABBC, PLAYER_CREATE, F_8004, F_705C, F_654C, HUD_CREATE, F_5B58, CAM_CREATE = (
    0x8C090740, 0x8C08ABBC, 0x8C088294, 0x8C088004, 0x8C08705C, 0x8C08654C, 0x8C08FEC8, 0x8C085B58, 0x8C08A138)

SIGS = {'njTranslate': 'pfff', 'sprite_draw_pos': 'iib20i'}


def _f(x):
    return struct.unpack('<I', struct.pack('<f', x))[0]


def _stage(t):
    """the stage's state, with the values its routines test near their limits"""
    c = t.rng.choice
    for i in range(2):
        t.poke8(STAGE + i, c((0, 5, 9, 10, 55, 110, 115, 119, 120)))
        t.poke8(STAGE + 0x0A + i, t.u32(0, 3) << 4 | t.u32(0, 3))
    t.poke8(STAGE + 0x14, t.u32(2, 12))
    t.poke8(STAGE + 0x15, c((0, 1, 7, 255)))
    t.poke8(STAGE + 0x16, c((0, 1, 7, 255)))
    t.poke8(STAGE + 0x18, c((0, 2)))
    t.poke8(STAGE + 0x22, c((0, 0, 1, 5, 9)))
    t.poke8(STAGE + 0x23, c((0, 0, 1, 2, 119, 120, 120, 121, 127)))
    for i in range(20):
        t.poke8(FLAGS + i, c((0, 0, 0, 1, 2)))
    for off in (0x3A, 0x5E, 0x62):
        for i in range(2):
            v = c((0, 1, 2, 8, 9, 10, 0xFFFF))
            t.poke8(STAGE + off + 2 * i, v & 0xFF)
            t.poke8(STAGE + off + 2 * i + 1, v >> 8)
    t.pokef(POS, t.rng.uniform(0.0, 3000.0))
    for a in (SPEED, SPEED_TO, ACCEL):
        t.pokef(a, t.rng.uniform(0.0, 4.0))


def _ships(t):
    ships = []
    for i in range(2):
        ship = t.buf(0x6C)
        t.mem[ship - ARENA + 3] = t.rng.choice((4, 4, 0, 1))
        t.poke32(SHIPS + 4 * i, ship)
        ships.append(ship)
    return ships


def _work(t, words, path=None):
    """the stage task's work (with a task header before it), its script at pc"""
    pc = t.words(words)
    w = t.bytes(bytes(0x18) + struct.pack('<4I', t.rng.getrandbits(32), pc, path or t.buf(0x14),
                                           t.rng.getrandbits(32))) + 0x18
    return w


def _popup(t, state=None, sprite=None, y=None, alpha=None, frames=None):
    """a chain popup's work; state, sprite and y given where the caller needs that case"""
    c = t.rng.choice
    text = bytes(c(b'0123456789') for _ in range(12))
    if y is None:
        y = c((20.0, 47.0, 50.0, 63.0, 200.0, 417.0, 430.0, 440.0))
    if state is None:
        state = c((0, 0, 1, 1, 1, 2))
    if sprite is None:
        sprite = c((0x1130F, 0x1130F, 0x11301, 0x11308))
    if alpha is None:
        alpha = c((0, 32, 33, 100, 255, 255))
    if frames is None:
        frames = c((0, 2, 3, 31, 32, 33, 40))
    p = t.bytes(bytes(0x18) + struct.pack('<5f4B4BI3f', c((10.0, 31.0, 300.0, 609.0, 650.0)), y,
                                          t.rng.uniform(-50.0, 50.0), 0.5, 0.5, c((0, 10, 16, 17, 200, 255)),
                                          alpha, frames,
                                          state, t.u32(0, 5), 0, 0, 0,
                                          sprite, t.rng.uniform(-64.0, 0.0),
                                          t.rng.uniform(-64.0, 0.0), t.rng.uniform(-30.0, 0.0)) +
                text + struct.pack('<f', c((0.8, 0.825, 0.83, 1.0)))) + 0x18
    return p


def chain_popup_draw(t):
    # shallow: the matrix routines and sprite_draw_pos draw; njCalcScreen leaves the place as it was, so the
    # place is chosen around the limits it is kept inside
    t.shallow = True
    t.poke32(CAM, t.words([t.rng.getrandbits(32), t.rng.getrandbits(32), t.u32(0, 400)] + [0] * 0x23))
    t.poke32(DRAW_COLOR_A, t.rng.getrandbits(32))
    # the place clamps: the first frame's (state 0) with the max sprite's y under 64, and the others' over 432
    case = t.rng.randrange(10)
    if case == 0:
        return [_popup(t, 0, 0x1130F, t.rng.choice((20.0, 47.0, 50.0, 63.0)))]
    if case == 1:
        return [_popup(t, 0, 0x11301, t.rng.choice((440.0, 500.0)))]
    if case == 6:
        return [_popup(t, 0, 0x1130F, t.rng.choice((417.0, 430.0, 440.0)))]
    if case in (2, 3):
        return [_popup(t, 0)]
    if case == 4:
        return [_popup(t, 2)]
    if case == 5:                           # the max sprite's second draw: alpha 0xFF, frames without bit 2
        return [_popup(t, 1, 0x1130F, alpha=0xFF, frames=t.rng.choice((0, 32, 33, 40)))]
    return [_popup(t)]


def chain_popup_update(t):
    return [_popup(t)]


def chain_popup_create(t):
    # task_create replaced: no memory, or a work of junk; the score, the voice noted
    c = _Calls(t)
    c.replace(TASK_CREATE, 'ppii', t.rng.choice((0, t.buf(0x18 + 0x3C) + 0x18, t.buf(0x18 + 0x3C) + 0x18)), 1)
    c.replace(SCORE_ADD, 'ii', 0, 2)
    c.replace(MIDI_PLAY, 'ii', 0, 3)
    _stage(t)
    return [t.u32(0, 1), t.floats(3)]


def chain_add(t):
    c = _Calls(t)
    c.replace(POPUP_CREATE, 'ip', 0, 1)
    _stage(t)
    pl, colour = t.u32(0, 1), t.rng.choice((0, 1, 1, 2, 2, 3))
    if t.u32(0, 1):                         # the third of a colour: a chain
        t.poke8(STAGE + 0x0A + pl, (colour & 3) << 4 | 2)
    return [pl, colour, t.buf(12)]


def power_add(t):
    c = _Calls(t)
    c.replace(SCORE_ADD, 'ii', 0, 1)
    c.replace(SHOT_PLAY, 'ii', 0, 2)
    c.replace(MIDI_PLAY, 'ii', 0, 3)
    c.replace(F_9C7C, 'i', 0, 4)
    _stage(t)
    for i in range(2):
        t.poke32(SHIPS + 4 * i, t.rng.getrandbits(32))
    return [t.u32(0, 1), t.rng.choice((1, 1, 2, 5, 10, 15))]


def script_op04(t):
    _stage(t)
    t.ret = 'r0'
    return [_work(t, [4, t.u32(0, 19)])]


def _no_task(t, c):
    """task_create gives no memory one time in four"""
    if t.u32(0, 3) == 0:
        c.replace(TASK_CREATE, 'ppii', 0, 9)


def script_op14(t):
    # deep: the camera move's task is made (8C080058), or there is no memory for it
    c = _Calls(t)
    _no_task(t, c)
    _stage(t)
    t.ret = 'r0'
    return [_work(t, [0x14, t.u32(0, 19), t.buf(4), t.rng.randrange(-10 ** 7, 10 ** 7), t.u32(1, 900)])]


def script_op18(t):
    c = _Calls(t)
    _no_task(t, c)
    _stage(t)
    t.ret = 'r0'
    return [_work(t, [0x18, t.u32(0, 19), t.buf(4), t.rng.randrange(-0x8000, 0x8000), t.u32(1, 900)])]


def stage_brake_create(t):
    c = _Calls(t)
    _no_task(t, c)
    _stage(t)
    t.ret = 'r0'
    return [t.f(0.0, 5000.0), t.f(0.001, 2.0)]


def script_run(t):
    # a script of ops that wait or not by the state, calls of recorders, stores; it stops at the first wait.
    # path_eval noted
    c = _Calls(t)
    c.replace(PATH_EVAL, 'pfiii', 0, 1)
    c.replace(STOP_ALL, '', 0, 2)
    c.replace(F_2644, '', 0, 3)
    _stage(t)
    t.poke8(END_TITLE, t.rng.choice((0, 1)))
    t.poke8(MODE_PREV, t.rng.choice((6, 11)))
    pos = t.rng.uniform(0.0, 3000.0)
    t.pokef(POS, pos)
    near = lambda: int(round((pos + t.rng.uniform(-200.0, 200.0)) * 10000))
    words = []
    for k in range(t.u32(0, 8)):
        op = t.rng.choice((2, 3, 5, 6, 7, 8, 9, 0x0D, 0x12, 0x13, 0x16, 0x17))
        tag = 10 + k
        if op in (2, 3, 6, 7):
            words += [op]
        elif op == 5:
            words += [5, near()]
        elif op == 8:
            words += [8, c.recorder('', 0, tag)]
        elif op == 9:
            words += [9, c.recorder('i', 0, tag), t.rng.getrandbits(32)]
        elif op == 0x0D:
            words += [0x0D, near(), c.recorder('', 0, tag)]
        elif op in (0x12, 0x16):
            words += [op, t.buf(4), t.rng.randrange(-10 ** 7, 10 ** 7)]
        else:
            words += [op, near(), t.buf(4), t.rng.randrange(-10 ** 7, 10 ** 7)]
    words += [0]
    return [_work(t, words)]


def _join(t, c):
    """stage_join's callees noted, with a credit or not"""
    c.replace(F_01BC, 'i', t.rng.choice((0, 1, 1)), 20)
    c.replace(F_25DC, 'i', 0, 21)
    c.replace(F_0A74, 'i', 0, 22)
    for i in range(2):
        pad = t.buf(0x34)
        struct.pack_into('<I', t.mem, pad - ARENA + 0x10, t.rng.choice((0, 8, 8, 0xFF, 0xF7)))
        t.poke32(PADS + 4 * i, pad)
    for a in (PLAYING, E50, E54):
        t.poke8(a, t.rng.choice((0, 0, 0, 1, 2, 3)))


def stage_task_draw(t):
    # deep: stage_join and the sprintf of the continue text are run; what draws or plays is noted (the text
    # with what it says and where)
    c = _Calls(t)
    c.replace(FADE_SET, 'iiii', 0, 1)
    c.replace(F_2644, '', 0, 2)
    c.replace(F_0370, 'i', 0, 3)
    c.replace(MIDI_PLAY, 'ii', 0, 4)
    c.replace(TEXT_DRAW, 'i--i', 0, 5, mem=((1, 3, 0, 4), (2, 5, 0, 4)))
    _join(t, c)
    _stage(t)
    ships = _ships(t)
    t.poke8(MODE_PREV, t.rng.choice((11, 11, 6, 7)))
    t.poke8(ATTRACT, t.rng.choice((0, 0, 0, 1)))
    t.poke8(PLAYS, t.u32(0, 3))
    t.poke8(CREDIT_D7C, t.rng.choice((0, 0, 0, 1)))
    t.poke8(COUNT_STOP, t.rng.choice((0, 1)))
    t.poke8(PAUSE_END, 0x55)
    t.poke8(FLAGS_E34, t.rng.getrandbits(8))
    if t.u32(0, 2) == 0:
        t.poke8(STAGE + 0x23, 0)
        t.poke8(STAGE + 0x22, t.rng.choice((1, 9)))
    if t.u32(0, 1):                         # the continue screen: the text drawn, the count going on
        for ship in ships:                  # both ships out, and flag 3 clear with flag 4 set or not: the text
            t.mem[ship - ARENA + 3] = 4
        t.poke8(PLAYING, 0)
        t.poke8(FLAGS + 1, 1)
        t.poke8(FLAGS + 2, 0)
        t.poke8(FLAGS + 3, 0)
        t.poke8(FLAGS + 4, t.u32(0, 1))
        t.poke8(E50, 0)
        t.poke8(E54, 0)
        t.poke8(STAGE + 0x23, t.rng.choice((120, 120, 120, 0)))     # the count's timer: 120 is the voice's frame
        t.poke8(MODE_PREV, 6)                                      # not the scene 11 branch, so the count runs
        t.poke8(ATTRACT, 0)
    return [_work(t, [0])]


def stage_task_update(t):
    # deep, the script run noted; the scroll's three numbers equal or not, the demo's frames near its ends
    c = _Calls(t)
    c.replace(FADE_SET, 'iiii', 0, 1)
    c.replace(FADE_START, 'iiii', 0, 2)
    c.replace(STOP_ALL, '', 0, 3)
    c.replace(SCRIPT_RUN, 'p', 0, 4)
    _stage(t)
    ships = _ships(t)
    cam = t.buf(0x98)
    t.poke32(CAM, cam)
    for off in range(0x118, 0x160, 4):
        t.poke32(STAGE + off, t.rng.getrandbits(32) if off not in (0x134, 0x140, 0x118, 0x11C, 0x120)
                 else _f(t.rng.uniform(-500.0, 500.0)))
    pick = t.u32(0, 3)
    if pick == 0:
        t.pokef(SPEED_TO, struct.unpack('<f', struct.pack('<f', 1.5))[0])
        t.pokef(SPEED, 1.5)
    t.poke8(MODE_PREV, t.rng.choice((11, 6, 6, 7)))
    t.poke8(ATTRACT, t.rng.choice((0, 1, 1)))
    t.poke8(PLAYING, t.rng.choice((0, 0, 1)))
    if t.u32(0, 1):
        t.poke8(FLAGS + 3, 0)
    if t.u32(0, 1):                         # the pause: both ships out, nothing else holding it
        for ship in ships:
            t.mem[ship - ARENA + 3] = 4
        t.poke8(PLAYING, 0)
        t.poke8(ATTRACT, 0)
        t.poke8(MODE_PREV, 6)
        t.poke8(FLAGS + 3, 0)
    t.poke32(LONG_175098, t.rng.getrandbits(32))
    pos = t.rng.uniform(0.0, 3000.0)
    t.pokef(POS, pos)
    path = t.words([3, _f(pos + t.rng.uniform(-5.0, 10.0)), 0, 0, 0])
    w = _work(t, [0], path)
    struct.pack_into('<I', t.mem, w - ARENA + 12, t.rng.choice((0xEE1, 0xEE1, 0xF3B, 0xF3B, 0, 0xEE2)))
    return [w]


def stage_begin_q(t):
    # deep: task_create and the small routines that only store are run, the rest noted
    c = _Calls(t)
    for k, (a, sig) in enumerate(((F_0740, ''), (F_2624, ''), (SCRIPT_RUN, 'p'), (CAM_CREATE, 'p'), (F_ABBC, ''),
                                  (PLAYER_CREATE, 'i'), (F_8004, ''), (F_705C, 'i'), (F_654C, 'i'),
                                  (HUD_CREATE, ''), (F_5B58, ''))):
        c.replace(a, sig, 0, k + 1)
    _stage(t)
    t.poke32(CAM, t.buf(0x98))
    t.poke32(SHIPS, t.rng.getrandbits(32))
    t.poke32(SHIPS + 4, t.rng.getrandbits(32))
    for off in (0x50, 0x54, 0x58):
        t.poke32(STAGE + off, t.rng.getrandbits(32))
    t.poke8(MODE_PREV, t.rng.choice((11, 6, 7)))
    t.poke8(ATTRACT, t.rng.choice((0, 1)))
    return [t.words([0])]
