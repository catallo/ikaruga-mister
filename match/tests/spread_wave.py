"""tests for match/src/spread_wave.c (tools/difftest.py; match/GUIDE.md says how they are written). A ring is made
by wave_create, which runs for real (its vertices from syMalloc, which the test's allocator serves); the colour byte,
the place and the angles are the caller's."""


def _args(t):
    """a colour (any number), a place (three floats) and three angles"""
    return [t.u32(0, 0xFFFFFFFF), t.values([t.rng.uniform(-30, 30), t.rng.uniform(-40, 40), t.rng.uniform(-2, 2)]),
            t.words([t.rng.randint(0, 0xFFFF), t.rng.randint(0, 0xFFFF), t.rng.randint(0, 0xFFFF)])]


# -- spread_wave_close -----------------------------------------------------------------------------------------------
def spread_wave_close(t):
    t.ret = None
    return _args(t)


# -- spread_wave_burst -----------------------------------------------------------------------------------------------
def spread_wave_burst(t):
    t.ret = None
    return _args(t)
