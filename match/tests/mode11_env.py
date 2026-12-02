"""tests for match/src/mode11_env.c (tools/difftest.py; match/GUIDE.md says how they are written). The fog's calls are
shallow (noted with their arguments); the light and the fog's values are the routine's own, compared in memory."""

SIGS = {'fog_range': 'ff', 'fog_color': 'ccc', 'fog_fade_set': 'f'}


def mode11_env(t):
    t.shallow = True
    t.ret = None
    return []
