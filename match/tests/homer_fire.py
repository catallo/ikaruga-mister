"""tests for match/src/homer_fire.c (tools/difftest.py; match/GUIDE.md says how they are written). homer_fire is a wrapper:
homer_create runs in both runs, with its matrix routines and polar_point replaced by recorders (as in homer.py); its task,
its hit object, the random numbers and atan2f run as the game's. The target is a pointer to three floats, or 0 (none)."""
import struct

from model import _Calls

SIGS = {}
NJ_PUSH, NJ_POP, NJ_UNIT, POLAR_POINT = 0x8C05A460, 0x8C05A2DC, 0x8C05D20C, 0x8C0796E0


def homer_fire(t):
    c = _Calls(t)
    c.replace(NJ_PUSH, '')
    c.replace(NJ_POP, '')
    c.replace(NJ_UNIT, 'i')
    words = [struct.unpack('<I', struct.pack('<f', t.rng.uniform(-6.0, 6.0)))[0] for _ in range(3)]
    c.replace(POLAR_POINT, 'fi-', put=((1, words),))
    t.ret = 'r0'
    speed = t.f(0.5, 20.0)
    team = t.u32(0, 3)
    pos = t.floats(3, -30, 30)
    ang = t.u32(0, 0xFFFF)
    target = t.floats(3, -30, 30) if t.u32(0, 1) else 0
    return [speed, team, pos, ang, target]
