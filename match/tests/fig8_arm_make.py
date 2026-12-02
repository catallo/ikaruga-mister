"""tests for match/src/fig8_arm_make.c (tools/difftest.py; match/GUIDE.md says how they are written). The bolt is made by
task_create and its hit object by obj_init, both run as the game's own (deep): the work's fields, the header and the
hit object are compared. The no-memory path is reached by the last five calls (task_create gets no memory)."""


def fig8_arm_make(t):
    """the make: speed (a float), the kind (the hit team: low byte), the place (two floats), the angle and the turn"""
    t.ret = 'r0'
    kind = t.rng.choice((0x11, 0x22, t.u32(0, 0xFFFF)))
    return [t.f(-1, 1), kind, t.floats(2, -30, 30), t.u32(0, 0xFFFF), t.u32(0, 0xFFFF)]
