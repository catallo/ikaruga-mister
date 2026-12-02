"""tests for match/src/stage_objs_c.c (tools/difftest.py; match/GUIDE.md says how they are written). Each routine
makes its objects by FUN_8c0d0484, which is shallow: each call is noted with its arguments (the float and the four
integers), and the routine is straight-line, so every call runs the whole routine."""

SIGS = {'FUN_8c0d0484': 'fiihh'}


def _shallow(t, args=()):
    t.shallow = True
    return list(args)


def stage_objs_c(t):
    return _shallow(t)


def stage_objs_d(t):
    return _shallow(t)
