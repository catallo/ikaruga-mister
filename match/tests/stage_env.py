"""tests for match/src/stage_env.c (tools/difftest.py; match/GUIDE.md says how they are written)"""
SIGS = {'fog_range': 'ff', 'fog_color': 'iii'}


def stage_env_1(t):
    t.shallow = True
    t.ret = None
    return []


def stage_env_2(t):
    t.shallow = True
    t.ret = None
    return []


def stage_light_warm(t):
    t.ret = None
    return []
