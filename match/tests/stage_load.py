"""tests for match/src/stage_load.c (tools/difftest.py; match/GUIDE.md says how they are written)"""
from common import TASK_LISTS

SIGS = {
    'bank_load_ex': 'ipip>i', 'bank_free': 'i', 'wipe_create': 'i', 'collide_init': '',
    'stage_load_bg00': 'i', 'stage_load_bg01': 'i', 'stage_load_obj01': 'i',
}


def _bg(t, async_):
    t.shallow = True
    t.ret = None
    return [async_]


def stage_load_bg00(t):
    return _bg(t, t.u32(0, 1))


def stage_load_bg01(t):
    return _bg(t, t.u32(0, 1))


def stage_load_obj00(t):
    return _bg(t, t.u32(0, 1))


def stage_load_obj01(t):
    return _bg(t, t.u32(0, 1))


def stage_load_bg02(t):
    return _bg(t, t.u32(0, 1))


def stage_load_bg02b(t):
    return _bg(t, t.u32(0, 1))


def stage_load_bg03(t):
    return _bg(t, t.u32(0, 1))


def stage_load_boss(t):
    return _bg(t, t.u32(0, 1))


def stage_load_all(t):
    t.shallow = True                    # the banks' loads: noted with their arguments, not run
    t.ret = None
    return []


def stage_load_free(t):
    t.shallow = True
    t.ret = None
    return []


def stage_wipe(t):
    t.shallow = True
    t.ret = None
    return []


def stage_clear_lists(t):
    t.ret = None
    return []
