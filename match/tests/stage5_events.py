"""tests for match/src/stage5_events.c (tools/difftest.py; match/GUIDE.md says how they are written). The stage's event
records are the game's own data, and stage_events_create runs as the game's (it makes the task)."""


def stage5_events_start(t):
    t.ret = None
    return []
