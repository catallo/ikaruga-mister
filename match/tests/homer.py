"""tests for match/src/homer.c (tools/difftest.py; match/GUIDE.md says how they are written)"""
import struct

from model import _Calls

NJ_PUSH, NJ_POP, NJ_UNIT, POLAR_POINT = 0x8C05A460, 0x8C05A2DC, 0x8C05D20C, 0x8C0796E0

# 8C0927C4-8C0927DA (a flicker range of 15 with a base of 0x11008) is the branch of a second `flags & 2` test made after
# the first found it clear: the game's compiler left it in, with the flag still tested as zero, so it is never taken.
UNREACHED = {'homer_create': 'the second `flags & 2` test (8C0927C0) repeats the first, which found it clear: 8C0927C4-8C0927DA never run'}


def homer_create(t):
    # the matrix routines and polar_point are replaced by recorders (polar_point gives a velocity chosen here, the
    # same in both runs); everything else is run: task_create, obj_init, the random numbers, atan2f, njSqrt
    c = _Calls(t)
    c.replace(NJ_PUSH, '')
    c.replace(NJ_POP, '')
    c.replace(NJ_UNIT, 'i')
    words = [struct.unpack('<I', struct.pack('<f', t.rng.uniform(-6.0, 6.0)))[0] for _ in range(3)]
    c.replace(POLAR_POINT, 'fi-', put=((1, words),))
    t.ret = 'r0'
    pos = t.floats(3, -30.0, 30.0)
    if t.u32(0, 2) == 0:
        t.poke32(pos + 8, 0)                                 # z 0: the size 1.0003
    target = t.floats(3, -30.0, 30.0) if t.u32(0, 2) else 0  # a target, or none
    return [t.f(0.5, 6.0), t.f(0.1, 3.0), t.u32(0, 0xFFFFFFFF), t.u32(0, 0xFF), t.u32(0, 255), pos,
            t.u32(0, 0xFFFF), target]
