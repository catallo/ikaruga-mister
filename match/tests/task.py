"""tests for match/src/task.c (tools/difftest.py; match/GUIDE.md says how they are written)"""
import struct

from common import TASK_LISTS, _tasks


def task_create(t):
    lst = t.u32(0, 6)
    if t.u32(0, 2):
        a = _tasks(t, t.u32(1, 4))
        t.poke32(TASK_LISTS + 8 * lst, a[0])
        t.poke32(TASK_LISTS + 8 * lst + 4, a[-1])
    t.ret = 'r0'
    return [0x8C080830, 0x8C080790, t.u32(0, 0x200), lst]


def task_list_end(t):
    lst = t.u32(0, 6)
    a = _tasks(t, t.u32(0, 8))
    if a:
        t.poke32(TASK_LISTS + 8 * lst, a[0])
        t.poke32(TASK_LISTS + 8 * lst + 4, a[-1])
    return [lst, t.rng.choice((0, 0x20, 0x7F, 0x80, 199, 200, 0xFF, 0x180))]


def task_list_free(t):
    return task_list_end(t)
