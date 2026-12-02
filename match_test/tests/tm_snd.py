"""tests for match_test/src/tm_snd.c (tools/difftest.py with IKA_PROG=test; match/GUIDE.md says how they are written).
The library's call is shallow (noted)."""

SIGS = {'sdSysFinish': ''}


def tm_snd_finish(t):
    t.shallow = True
    t.ret = None
    return []
