"""tests for match/src/wheel_make.c (tools/difftest.py; match/GUIDE.md says how they are written). The wheel's work
(0x7BC bytes, its task header before it) is junk, as the board's is; the task and model calls are recorders (_Calls)
that note their arguments and return what the test chooses (task_create gives no work every fifth call, so the make's
early exit runs too). box_init runs: it is the game's own code."""
from model import _Calls

TASK_CREATE = 0x8C079314
MODEL_NODES_OPEN = 0x8C07AC60
MODEL_NODES_CLOSE = 0x8C07ACD8
OBJ_INIT = 0x8C08A394
SIGS = {'task_create': 'ppii>p', 'model_nodes_open': 'i>p', 'model_nodes_close': 'p', 'obj_init': 'pchhpp'}
_CALLS = [0]


def _next():
    """which of the 25 calls this is (0 to 24, in order)"""
    _CALLS[0] += 1
    return (_CALLS[0] - 1) % 25


def wheel_end(t):
    t.ret = None
    _next()
    work = t.buf(0x7BC)                                       # the five arms' nodes at +0x208 are junk pointers
    _Calls(t).replace(MODEL_NODES_CLOSE, 'p')
    return [work]


def wheel_make(t):
    t.ret = None
    k = _next()
    base = t.buf(0x18 + 0x7BC)                                # the task header (end at +0xC), then the work
    arm = base + 0x18
    nodes = t.buf(0x400)
    c = _Calls(t)
    c.replace(TASK_CREATE, 'ppii>p', ret=0 if k % 5 == 4 else arm)
    c.replace(MODEL_NODES_OPEN, 'i>p', ret=nodes)
    c.replace(OBJ_INIT, 'pchhpp')
    return [t.buf(0x380)]
