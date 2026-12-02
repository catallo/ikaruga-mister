"""tests for match/src/track.c (tools/difftest.py; match/GUIDE.md says how they are written)"""
TRACK_START, TRACK_STEP = 0x8C08B248, 0x8C08B258


def _steps(t, n, end):
    """a table of n steps (value, hold, flags): the last one ends or loops, the others are plain"""
    w = []
    for i in range(n):
        flags = t.rng.choice((0, 0, 0x40000000, 0x0001)) if i + 1 < n else end
        w += [t.u32(0, 0xFFFFFFFF), (flags | t.u32(0, 3))]
    return t.words(w), w


def track_start(t):
    n = t.u32(1, 4)
    steps, _ = _steps(t, n, t.rng.choice((0x80000000, 0x40000000, 0)))
    tr = t.buf(0xC)
    t.ret = None
    return [tr, steps]


def track_step(t):
    n = t.u32(1, 4)
    steps, w = _steps(t, n, t.rng.choice((0x80000000, 0x40000000, 0x80000000)))
    idx = t.u32(0, n - 1)
    hold = t.u32(0, 2)
    if t.u32(0, 3) == 0:
        hold = 0                                       # the step is over: the next one, or the end
    tr = t.words([steps, t.u32(0, 0xFFFFFFFF), idx | hold << 16])
    t.ret = 'r0'
    return [tr]
