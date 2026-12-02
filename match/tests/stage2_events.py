"""tests for match/src/stage2_events.c (tools/difftest.py; match/GUIDE.md says how they are written). Each starts the
stage events of its table: stage_events_create is shallow (noted with the table's address)."""
SIGS = {'stage_events_create': 'p'}


def stage2_events_a(t):
    t.ret = None
    t.shallow = True
    return []


def stage2_events_b(t):
    t.ret = None
    t.shallow = True
    return []


def stage2_events_c(t):
    t.ret = None
    t.shallow = True
    return []


def stage2_events_d(t):
    t.ret = None
    t.shallow = True
    return []
