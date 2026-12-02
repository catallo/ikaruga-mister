"""tests for match/src/stage_objs_e.c (tools/difftest.py; match/GUIDE.md says how they are written). The routine is
straight-line: its five objects (FUN_8c0d0484, shallow: each call noted with its float and integers) and its timer
(timer_make, noted with its frames)."""

SIGS = {'FUN_8c0d0484': 'fiihh', 'timer_make': 'i'}


def stage_objs_e(t):
    t.shallow = True
    return []
