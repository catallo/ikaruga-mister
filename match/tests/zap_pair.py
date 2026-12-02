"""tests for match/src/zap_pair.c (tools/difftest.py; match/GUIDE.md says how they are written). zap_make is a recorder
(_Calls) that notes the spec it is given: the words the routine sets (not the three the game leaves to the stack) and
the bytes at 0x39 to 0x3D. The place's x and span, dx and the side are drawn so that both sides of each test run."""
from model import _Calls

ZAP_MAKE = 0x8C0B0DC0


def zap_pair_make(t):
    t.ret = None
    c = _Calls(t)
    c.replace(ZAP_MAKE, '-', 0, tag=1, mem=[(0, 3, 0, 4), (0, 8, 0x18, 4), (0, 5, 0x39, 1, 'b')])
    place = t.values([t.rng.uniform(-9, 9), t.rng.uniform(-60, 60), t.rng.uniform(0.5, 9.0)])
    dx = t.f(0.0, 0.0) if t.u32(0, 2) == 0 else t.f(-40.0, 40.0)     # dx 0 (the first zap's sound) now and then
    return [dx, place, t.u32(0, 2), t.u32(0, 1), t.u32(0, 1)]
