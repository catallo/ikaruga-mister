"""tests for match/src/fig8_more.c (tools/difftest.py; match/GUIDE.md says how they are written). The controller's work
(0x4608 bytes, its task header (0x18) before it) is junk with the fields that steer the routine set by a case (the call's
number picks it: CASES). fig8_shape_step runs njSin, njCos, __l_divs and __l_mods as the game's own; the wisps, pieces,
fans, slot spread and the aim are recorders (the aim gives a chosen angle back). fig8_make runs the hit objects' set-up
(obj_init, obj_make) as the game's own; its task, its shape and its model nodes are recorders that give a work back."""
import random
import struct

from model import _Calls
from main import _addr

W = 0x4608
STAGE_FLAGS = 0x8C1E7D50        # stage_state_q +0x2C: bit 2 tightens the waves
SETTING = 0x8C174E18
GAPS = (30, 40, 45, 50, 55)
LIM, SUB = (1536, 1280, 1024), (16, 64, 96)
FAN_MAKE, WISP_AIM_C, SPARK_PIECE_MAKE, SLOT_SPREAD_SET, AIM_ANGLE = 0x8C0C9730, 0x8C091780, 0x8C0C6B44, 0x8C0C5ACC, 0x8C094550
TASK_CREATE, MODEL_NODES_OPEN = 0x8C079314, 0x8C07AC60


def _cases():
    c = []
    for team in (0, 1):
        for timer in (60, 59, 61, 0, 0xFFFF):
            c.append((0, dict(timer=timer, team=team)))
        for timer in (0, 59, 60, 61, 62, 63, 64, 100, 0xEE, 0xEF, 0xF0, 0xF1, 0x103, 0x104, 0x105, 0x106, 0xFFFF):
            c.append((1, dict(timer=timer, team=team)))
    c.append((2, {}))
    c.append((4, {}))
    c.append((200, dict(team=1)))
    c.append((2, dict(team=1, level=4)))
    # a period's end (the period over, or not, the gap) and the rock's start
    for level in range(5):
        g = GAPS[level]
        for period in (g - 1, g, g + 1, g + 2, 0x51):
            c.append((3, dict(level=level, period=period, tick=period - 1, team=period & 1, rock_on=period & 1, flag=0)))
        c.append((3, dict(level=level, period=0x51, tick=0x51 - 16 - 1, rock_on=0, team=level & 1, flag=0)))
        c.append((3, dict(level=level, period=g + 5, tick=g + 5 - 16 - 1, rock_on=0, team=(level + 1) & 1, flag=0)))
    # the rock: each frame, the team bit
    for team in (0, 1):
        for rt in range(17):
            c.append((3, dict(period=0x40, tick=3, rock_on=1, rock_t=rt, team=team, flag=0, wave_n=1)))
    c.append((3, dict(period=0x40, tick=3, rock_on=0, rock_t=7, team=0, flag=0)))
    # the stage's flag: the period up by 0x18, and over 0x51
    for period in (0x10, 0x20, 0x30, 0x39, 0x3A, 0x40, 0x50, 0x51, 0x60):
        c.append((3, dict(period=period, tick=2, flag=4, team=period & 1, level=period % 5)))
        c.append((3, dict(period=period, tick=2, flag=0, team=period & 1, level=period % 5)))
        c.append((3, dict(period=period, tick=2, flag=(1, 3, 2, 0x20, 0x40, 0x80)[period % 6], team=period & 1, level=period % 5)))
    # the waves: the pattern, the setting, the step against the limit, the timer's low bits, the team bit
    for wn in (0, 1):
        for setting in range(3):
            for sd in (1, 0, -1, 600):
                for tm in (0, 1, 2, 4):
                    for team in (0, 1):
                        if wn == 0 and (sd != 1 or setting):
                            continue
                        p = (30, 36, 45, 51, 54)[(setting + tm + team) % 5]
                        c.append((3, dict(period=p, tick=(p // 3) * 2 - 1, wave_n=wn, setting=setting, step=LIM[setting] + sd,
                                          timer=tm + 8 * team, team=team, flag=0, level=0)))
    # no wave this frame
    for p in (30, 33, 54):
        c.append((3, dict(period=p, tick=(p // 3) * 2, wave_n=1, setting=1, step=3000, timer=5, team=1, flag=0, level=0)))
        c.append((3, dict(period=p, tick=(p // 3) * 2, wave_n=0, setting=2, step=3000, timer=4, team=0, flag=0, level=0)))
    return c


CASES = _cases()


def _index(t, name):
    for s in range(len(CASES) + 64):
        if random.Random(s * 7919 + len(name)).getstate() == t.rng.getstate():
            return s
    return 0


def fig8_shape_step(t):
    t.ret = None
    r = t.rng
    state, o = CASES[_index(t, 'fig8_shape_step') % len(CASES)]
    t.poke8(STAGE_FLAGS, o.get('flag', r.choice((0, 4, 2, 6, 1, 3, 5))))
    setting = o.get('setting', r.randrange(3))
    t.poke8(SETTING, setting)
    c = _Calls(t)
    c.replace(FAN_MAKE, 'ppcc', tag=1)
    c.replace(WISP_AIM_C, 'fib12i', tag=2)
    c.replace(SPARK_PIECE_MAKE, 'pc', tag=3)
    c.replace(SLOT_SPREAD_SET, 'p', tag=4)
    c.replace(AIM_ANGLE, 'ib12', tag=5, ret=r.getrandbits(32) & 0xFFFF)
    w = bytearray(r.getrandbits(8) for _ in range(W))
    level = o.get('level', r.randrange(5))

    def s(off, fmt, *v):
        struct.pack_into(fmt, w, off, *v)

    s(0x01, '<B', state)
    s(0x03, '<B', level)
    s(0x0C, '<H', o.get('timer', r.choice((0, 59, 60, 61, 100, 0x104, 0x105, r.randrange(0x10000)))))
    s(0x10, '<i', r.randint(-0x20000, 0x20000))
    s(0x15E, '<B', o.get('rock_on', r.randint(0, 1)))
    s(0x15F, '<B', o.get('rock_t', r.randrange(17)))
    s(0x160, '<B', o.get('wave_n', r.randrange(256)))
    s(0x162, '<H', o.get('tick', r.randrange(0x60)))
    s(0x164, '<H', o.get('period', r.randrange(3, 0x60)))
    s(0x174, '<ff', r.uniform(0, 98304), r.uniform(0, 98304))
    s(0x17C, '<f', r.choice((0.0, 1.0, 2.4999, 2.5, 3.0)))
    s(0x18C, '<i', o.get('step', r.choice((0x1000, 0x0FF0, r.randrange(0, 0x3000)))))
    s(0x484, '<H', r.getrandbits(16))
    w[0x486] = (r.randrange(256) & ~1) | o.get('team', r.randint(0, 1))
    return [t.bytes(bytes(0x18) + bytes(w)) + 0x18]


fig8_shape_step.calls = len(CASES)


def _make_index(t):
    for s in range(64):
        if random.Random(s * 7919 + len('fig8_make')).getstate() == t.rng.getstate():
            return s
    return 1


def fig8_make(t):
    """the make: the task (or none), the shape and nodes set up, the nine hit objects (by the stage setting 0, 1 or 2)"""
    t.ret = None
    r = t.rng
    k = _make_index(t)
    c = _Calls(t)
    work = t.bytes(bytes(0x18) + bytes(r.getrandbits(8) for _ in range(W))) + 0x18
    c.replace(TASK_CREATE, 'ppii', ret=(work if k % 5 else 0))
    c.replace(_addr('njInitShape'), 'pi')
    c.replace(MODEL_NODES_OPEN, 'i', ret=t.buf(0x100))
    t.poke8(SETTING, r.choice((0, 1, 2, 3)))
    return [r.randrange(256)]


fig8_make.calls = 15
