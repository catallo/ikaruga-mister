"""tests for match/src/rank_logo.c (tools/difftest.py; match/GUIDE.md says how they are written). The pause flag (8C174E40)
and the angle's period (8C11558C) are poked: the period both signs and the rest. The model and matrix routines are shallow:
noted with their arguments (the frame is a float, the matrix a pointer into the routine's own frame). motion_step is
shallow too (it reads the model's motion from the bank). task_create is a recorder; the light init runs as the game's."""
import struct

from model import _Calls

PAUSED = 0x8C174E40
PERIOD = 0x8C11558C
TASK_CREATE = 0x8C079314
SIGS = {
    'njPostMultiMatrix': 'ip', 'njSetCamera': 'p', 'FUN_8c058d14': 'pp', 'motion_step': 'iiipf>i',
    'model_draw': 'ii', 'model_draw_motion': 'fiii', 'njGetMatrix': 'p', 'njUnitMatrix': 'i',
}
_CALLS = {}


def _next(name):
    """which of the 25 calls of this routine's test this is, counted per routine"""
    _CALLS[name] = _CALLS.get(name, 0) + 1
    return _CALLS[name] % 25


def rank_light_init(t):
    """no arguments: the light is set as it is"""
    t.ret = None
    return []


def rank_logo_update(t):
    """the angle and the frame as floats (one call in four with the angle past 2**32, so a period of -1, which is 2**32
    as an unsigned number, wraps it), the period (both signs, small and large, 0, -1, -3); the pause flag (0 most calls,
    not 0 in some): the update does nothing then"""
    n = _next('rank_logo_update')
    t.shallow = True
    t.ret = None
    t.poke8(PAUSED, 1 if n % 6 == 5 else 0)
    t.poke32(PERIOD, t.rng.choice((0x168, 0x40, 0x10000, 0, -1, -3, t.rng.randint(0, 0x7FFF))))
    angle = t.rng.uniform(4.3e9, 4.9e9) if n % 4 == 3 else t.rng.uniform(0, 400)     # past 2**32: the period -1 wraps
    w = t.bytes(struct.pack('<2f', angle, t.rng.uniform(-100, 400)))
    return [w]


def rank_logo_draw(t):
    """the frame and the pause flag as in rank_logo_update; the logo's objects and matrix are noted, not drawn"""
    n = _next('rank_logo_draw')
    t.shallow = True
    t.ret = None
    t.poke8(PAUSED, 1 if n % 6 == 5 else 0)
    w = t.bytes(struct.pack('<2f', t.rng.uniform(-50, 50), t.rng.uniform(-50, 400)))
    return [w]


def rank_logo_make(t):
    """the task made (recorded; for one call in 5 the make gets nothing): the light set, the flag written, the task's
    angle and frame zeroed"""
    n = _next('rank_logo_make')
    buf = t.buf(8)
    c = _Calls(t)
    c.replace(TASK_CREATE, 'ppii', ret=0 if n % 5 == 4 else buf, tag=1)
    t.ret = None
    return []
