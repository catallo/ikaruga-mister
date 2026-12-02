"""tests for match/src/turn_task.c (tools/difftest.py; match/GUIDE.md says how they are written). The turning task's
work is its angle (a float). task_create is a recorder (model.py's _Calls) that notes its arguments and gives back the
work the test chooses; the draw is shallow (the matrix calls and obj_draw_parts are noted with their arguments)."""
import struct

from model import _Calls

TASK_CREATE = 0x8C079314
CASES = (0.0, 398.0, 399.0, 399.5, 400.0, 401.0, 10.0)
SIGS = {'njPushMatrixEx': '', 'njPopMatrixEx': '', 'njTranslate': 'pfff', 'obj_draw_parts': 'pi'}
_CALLS = {}


def _next(name):
    """the number of this call of the routine's test, from 0"""
    _CALLS[name] = _CALLS.get(name, 0) + 1
    return _CALLS[name] - 1


def turn_task_update(t):
    a = CASES[_next('turn_task_update') % len(CASES)]
    w = t.floats(1, a, a)
    t.ret = None
    return [w]


def turn_task_draw(t):
    t.shallow = True
    a = t.rng.uniform(-10, 410)
    w = t.floats(1, a, a)
    return [w]


def turn_task_make(t):
    c = _Calls(t)
    work = t.bytes(bytes(t.rng.getrandbits(8) for _ in range(8))) if t.u32(0, 3) else 0
    c.replace(TASK_CREATE, 'ppii>p', work)
    return []


def turn_task_make_jump(t):
    c = _Calls(t)
    work = t.bytes(bytes(t.rng.getrandbits(8) for _ in range(8))) if t.u32(0, 3) else 0
    c.replace(TASK_CREATE, 'ppii>p', work)
    return []
