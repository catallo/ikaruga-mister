"""tests for match/src/nj_3d_view.c (tools/difftest.py; match/GUIDE.md says how they are written). njTan's angle is
any 32-bit value: its low 16 bits are the angle, and njSetPerspective's half is the shift of the whole. _nj_screen_ is
set to random fields (the aspect and the screen size the routine reads)."""

SCREEN = 0x8C11EB08        # _nj_screen_: NJS_SCREEN (nj_system.c)


def njTan(t):
    t.ret = 'fr0'
    return [t.rng.choice((0, 0x4000, 0xC000, 0x8000, t.rng.getrandbits(32), t.rng.randrange(-65536, 65536)))]


def njSetPerspective(t):
    for off in range(0, 48, 4):
        t.pokef(SCREEN + off, t.rng.uniform(-400.0, 400.0))
    t.pokef(SCREEN + 28, t.rng.uniform(0.1, 2.0))       # ax
    t.pokef(SCREEN + 32, t.rng.uniform(0.1, 2.0))       # ay
    t.pokef(SCREEN + 40, t.rng.uniform(100.0, 700.0))   # w
    return [t.rng.choice((0, 0x2000, 0x4000, -0x2000, -1, 1, t.rng.getrandbits(32), t.rng.randrange(-2**31, 2**31)))]


def njControl3D(t):
    return [t.rng.getrandbits(32)]
