"""tests for match/src/gate.c (tools/difftest.py; match/GUIDE.md says how they are written). The draws and the task
calls are shallow: the matrix calls, the models and the task routines are noted with their arguments (SIGS). The
stage's place (stage_state_q +0x40) is poked, so each update ends the task on some calls and not on others."""

STAGE_POS = 0x8C1E7D24 + 0x40          # stage_state_q +0x40: stage_pos

SIGS = {'njPushMatrixEx': '', 'njPopMatrixEx': '', 'njTranslate': 'ifff', 'model_draw': 'ii>i',
        'task_create': 'ppii>p', 'task_end': 'p'}
_CALLS = [0]


def _next():
    """the call's number, 0 to 24 over the 25 calls"""
    _CALLS[0] += 1
    return (_CALLS[0] - 1) % 25


def gate_a_draw(t):
    t.ret = None
    t.shallow = True
    return [t.buf(0x18)]


def gate_b_draw(t):
    t.ret = None
    t.shallow = True
    return [t.buf(0x18)]


def gate_a_update(t):
    t.ret = None
    t.shallow = True
    k = _next()
    pos = t.rng.uniform(1280.0, 1320.0) if k % 2 else t.rng.uniform(1000.0, 1299.0)
    if k % 5 == 0:                                  # exactly 1300: the end (1300 or more) is reached
        pos = 1300.0
    t.pokef(STAGE_POS, pos)
    return [t.buf(0x18)]


def gate_b_update(t):
    t.ret = None
    t.shallow = True
    k = _next()
    pos = t.rng.uniform(880.0, 920.0) if k % 2 else t.rng.uniform(500.0, 899.0)
    if k % 5 == 0:                                  # exactly 900: the end (900 or more) is reached
        pos = 900.0
    t.pokef(STAGE_POS, pos)
    return [t.buf(0x18)]


def gate_make(t):
    t.ret = None
    t.shallow = True
    return []
