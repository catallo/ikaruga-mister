"""tests for match/src/ikmath.c (tools/difftest.py; match/GUIDE.md says how they are written)"""
import struct



def vec_to_angles(t):
    return [t.floats(3), t.buf(4), t.buf(4)]
