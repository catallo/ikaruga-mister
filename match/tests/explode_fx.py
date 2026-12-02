"""tests for match/src/explode_fx.c (tools/difftest.py; match/GUIDE.md says how they are written)"""
SIGS = {
    'kill_burst': 'fippi', 'sparks_burst_q': 'ipiiffffi', 'snd_shot_play': 'pi',
}


def explode_at(t):
    t.shallow = True
    t.ret = None
    junk = bytes(t.rng.randrange(256) for _ in range(0x20))
    return [t.bytes(bytes(0x18) + junk) + 0x18]         # a work whose place (+4) is junk: noted, as a pointer
