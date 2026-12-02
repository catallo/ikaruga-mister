"""tests for match/src/boss2_hooks.c (tools/difftest.py; match/GUIDE.md says how they are written). Each routine is a
thunk: its matrix is saved by njGetMatrix (pure: the game's own code runs, deep) into the work it is given, at the
offset of its routine. The two scale routines (nodes 1 and 2) call njScale with 0, 1, 1, 0: pure too, so deep."""
def _save(t):
    t.ret = None
    return [t.buf(0x700)]


def _scale(t):
    t.ret = None
    return [t.buf(0x700)]


def boss2_node0_before(t):
    return _save(t)


def boss2_node1_before(t):
    return _scale(t)


def boss2_node2_before(t):
    return _scale(t)


def boss2_node5_before(t):
    return _save(t)


def boss2_node6_before(t):
    return _save(t)


def boss2_node7_before(t):
    return _save(t)


def boss2_node8_before(t):
    return _save(t)


def boss2_hit_a(t):
    return _save(t)


def boss2_hit_b(t):
    return _save(t)
