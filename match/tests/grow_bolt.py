"""tests for match/src/grow_bolt.c (tools/difftest.py; match/GUIDE.md says how they are written). grow_bolt_make runs
deep: its task (the work, 0x74 bytes; the last five runs have none) and obj_init, rand16 and the game's own code run in
both runs. The place is two floats; the team's side bit (in the hit object's byte +0x22) takes both values."""

SIGS = {}


def grow_bolt_make(t):
    t.ret = 'r0'
    pos = t.floats(2, -30, 30)
    return [t.u32(0, 3), pos, t.u32(0, 0xFFFF), t.u32(0, 0x20)]
