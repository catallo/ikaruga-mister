"""tests for match/src/stage4_node.c (tools/difftest.py; match/GUIDE.md says how they are written). The part's work is
0x8C bytes with its task header before it: its place, its angle about Y, and its far point and scale are set by the hook.
njCalcPointEx (the point through the matrix) is a recorder: the test's image has no matrix, so it notes the point it is
given (the table words, so each word of the two tables shows) and writes a chosen result. njRotateY and the rest run.
The two tables (8C0F6A28, 8C0F6A34) are poked with new values in each call."""
import struct

from model import _Calls as _Base


def _f(x):
    """a float as its bits"""
    return struct.unpack('<I', struct.pack('<f', x))[0]

NJ_CALC_POINT_EX = 0x8C03C5E4      # njCalcPointEx(point, out): the point through the current matrix


def stage4_part_node(t):
    t.ret = None
    for k in range(3):
        t.pokef(0x8C0F6A28 + 4 * k, t.rng.uniform(-40, 40))
        t.pokef(0x8C0F6A34 + 4 * k, t.rng.uniform(-40, 40))
    c = _Base(t)
    c.replace(NJ_CALC_POINT_EX, 'pp', mem=[(0, 3, 0, 4)], put=((1, [_f(t.rng.uniform(-30, 30)) for _ in range(3)]),))
    b = bytearray(t.rng.getrandbits(8) for _ in range(0x8C))
    struct.pack_into('<3f', b, 4, t.rng.uniform(-30, 30), t.rng.uniform(-40, 40), t.rng.uniform(-2, 2))
    struct.pack_into('<i', b, 0x20, t.rng.randint(-0x8000, 0x8000))
    t.bytes(bytes(0x18))
    return [t.bytes(bytes(b))]
