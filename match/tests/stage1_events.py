"""tests for match/src/stage1_events.c (tools/difftest.py; match/GUIDE.md says how they are written)"""

SIGS = {'stage_events_create': 'p'}


def stage1_events_a(t):
    t.shallow = True
    t.ret = None
    return []


stage1_events_b = stage1_events_c = stage1_events_d = stage1_events_e = stage1_events_a
