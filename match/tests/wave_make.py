"""tests for match/src/wave_make.c (tools/difftest.py; match/GUIDE.md says how they are written). Deep: wave_create runs
as the game's, so the spec's values (through the wave it makes, with its vertices and its work) are compared. The place
and the turn are given as the caller's arrays."""


def _args(t):
    return [t.u32(0, 255), t.floats(3, -300.0, 300.0), t.words([t.u32(0, 0xFFFF) for _ in range(3)])]


def wave_flash_make(t):
    t.ret = None
    return _args(t)


def wave_fade_make(t):
    t.ret = None
    return _args(t)
