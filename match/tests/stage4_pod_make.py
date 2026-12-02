"""tests for match/src/stage4_pod_make.c (tools/difftest.py; match/GUIDE.md says how they are written). task_create,
model_nodes_open and obj_make are recorders: the work is the test's own memory, with its task header before it, and the
node tree is a buffer. The side is 0 or 1; the index runs from 0 to 7, since 4 to 7 are not made by the game and take the
last branch of the flip. Every third call makes no work (task_create gives 0), so the early return runs too. The index cycles 0 to 7 over the calls."""
from model import _Calls

_CALLS = [0]


def _a(name):
    from main import _addr
    return _addr(name)


def stage4_pod_make(t):
    c = _Calls(t)
    _CALLS[0] += 1
    n = _CALLS[0]
    made = t.buf(0x18 + 0x84) + 0x18 if n % 3 else 0
    c.replace(_a('task_create'), 'ppii>p', ret=made)
    c.replace(_a('model_nodes_open'), 'i>p', ret=t.buf(0x40))
    c.replace(_a('obj_make'), 'ppchhpp')
    return [t.buf(0x380), (n >> 3) & 1, n % 8]
