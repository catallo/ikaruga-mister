"""tests for match/src/fade_task.c (tools/difftest.py; match/GUIDE.md says how they are written)"""
import struct

from model import _Calls

STAGE_STATE = 0x8C1E7D24
TASK_CREATE = 0x8C079314
FOG_FADE_SET = 0x8C07CD9C
SIGS = {
    'fog_fade_set': 'f', 'fog_range': 'ff', 'task_end': 'p', 'task_create': 'ppii>p',
}


def fade_task_update(t):
    t.shallow = True
    t.ret = None
    level = t.rng.choice((-0.0025, 0.0, 0.5, 0.9975, 0.999, 1.0, 1.0001, 1.5, t.rng.uniform(-1.0, 2.0)))
    return [t.bytes(bytes(0x18) + struct.pack('<f', level)) + 0x18]


def fade_task_start(t):
    t.ret = None
    c = _Calls(t)
    c.replace(FOG_FADE_SET, 'f', tag=1)
    work = t.bytes(bytes(0x18 + 4)) + 0x18
    c.replace(TASK_CREATE, 'ppii>p', ret=work if t.u32(0, 3) else 0, tag=2)
    return []


def fog_task_update(t):
    t.shallow = True
    t.ret = None
    t.pokef(STAGE_STATE + 0x10C, t.rng.uniform(-30000.0, 30000.0))
    t.pokef(STAGE_STATE + 0x110, t.rng.uniform(-30000.0, 30000.0))
    return [t.u32(0, 0xFFFF)]


def fog_task_start(t):
    t.ret = None
    _Calls(t).replace(TASK_CREATE, 'ppii>p', ret=0, tag=1)
    return []
