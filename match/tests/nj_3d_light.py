"""tests for match/src/nj_3d_light.c (tools/difftest.py; match/GUIDE.md says how they are written). The light numbers
run from 0 (the shift of a negative index: no bit) to 6; the set's flag word and tables are the game's own, as the disc
has them, and the routines change only their words."""


def njCnkSetEasyMultiLightPoint(t):
    return [t.rng.randrange(0, 7), t.f(-500.0, 500.0), t.f(-500.0, 500.0), t.f(-500.0, 500.0)]


def njCnkSetEasyMultiLightRange(t):
    return [t.rng.randrange(0, 7), t.f(-300.0, 300.0), t.f(-300.0, 300.0)]


def njCnkSetSimpleMultiLightPoint(t):
    return [t.rng.randrange(0, 7), t.f(-500.0, 500.0), t.f(-500.0, 500.0), t.f(-500.0, 500.0)]


def njCnkSetSimpleMultiLightRange(t):
    return [t.rng.randrange(0, 7), t.f(-300.0, 300.0), t.f(-300.0, 300.0)]
