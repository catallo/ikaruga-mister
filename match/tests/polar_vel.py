"""tests for match/src/polar_vel.c (tools/difftest.py; match/GUIDE.md says how they are written)"""
import struct

from model import _Calls

NJ_PUSH, NJ_POP, POLAR_POINT = 0x8C05A460, 0x8C05A2DC, 0x8C0796E0


def part_vel_polar(t):
    # the matrix routines are recorders; polar_point is a recorder that gives the velocity chosen here (the same in
    # both runs), its three words written where its third argument points
    c = _Calls(t)
    c.replace(NJ_PUSH, '')
    c.replace(NJ_POP, '')
    words = [struct.unpack('<I', struct.pack('<f', t.rng.uniform(-6.0, 6.0)))[0] for _ in range(3)]
    c.replace(POLAR_POINT, 'fi-', put=((1, words),))
    t.ret = None
    return [t.buf(0x30), t.f(-8.0, 8.0)]
