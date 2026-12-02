"""tests for match/src/stage_objs.c (tools/difftest.py; match/GUIDE.md says how they are written). FUN_8c0d0484 (makes an
object) needs the hardware's object lists: it is shallow, each call noted with its arguments (f: the float in fr4)."""

SIGS = {'FUN_8c0d0484': 'fiihh'}


def _shallow(t):
    t.shallow = True
    t.ret = None
    return []


def stage_objs_a(t):
    return _shallow(t)


def stage_objs_b(t):
    return _shallow(t)
