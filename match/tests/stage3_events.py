"""tests for match/src/stage3_events.c (tools/difftest.py; match/GUIDE.md says how they are written)"""

from model import _Calls

SIGS = {'stage_events_create': 'p'}


def _a(name):
    from main import _addr
    return _addr(name)


def stage3_events_a(t):
    t.shallow = True
    t.ret = None
    return []


stage3_events_b = stage3_events_a


def timed_seq_fast_start(t):
    """a stage event's routine: the scroll speed (8C200DF4) is set to -1, then timed_seq_make (a recorder: it notes
    the kind and the record) is called for kinds 0 and 1 on the two records"""
    c = _Calls(t)
    c.replace(_a('timed_seq_make'), 'ip', tag=1)
    t.ret = None
    return [t.u32(0, 0xFFFFFFFF)]


def timed_seq_slow_start(t):
    """a stage event's routine: the scroll speed is set to -0.1, then timed_seq_make (a recorder) for kinds 0 to 3"""
    c = _Calls(t)
    c.replace(_a('timed_seq_make'), 'ip', tag=2)
    t.ret = None
    return [t.u32(0, 0xFFFFFFFF)]
