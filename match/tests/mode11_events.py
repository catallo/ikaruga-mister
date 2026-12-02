"""tests for match/src/mode11_events.c (tools/difftest.py; match/GUIDE.md says how they are written). stage_events_create
is a recorder (model.py's _Calls): it notes the table's address it is given."""
from model import _Calls

STAGE_EVENTS_CREATE = 0x8C0908FC


def mode11_events(t):
    c = _Calls(t)
    c.replace(STAGE_EVENTS_CREATE, 'p')
    return []
