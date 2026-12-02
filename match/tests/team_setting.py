"""tests for match/src/team_setting.c (tools/difftest.py; match/GUIDE.md says how they are written). The stage setting
(8C174E18, a byte) takes each value 0 to 3 over the 25 calls; the work's team byte (+4) is compared as memory."""

SIGS = {}
SETTING = 0x8C174E18


def team_setting(t):
    t.poke8(SETTING, t.rng.choice((0, 1, 2, 3)))
    return [t.buf(0x10)]
