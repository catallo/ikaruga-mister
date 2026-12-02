"""tests for match/src/loop_wrap.c (tools/difftest.py; match/GUIDE.md says how they are written). The two kinds' entries in
the table at 8C114274 are poked to small entries with a frame count (sometimes one with its sign bit set), so the run's
length is the test's; the position is stepped by a speed from -6 to 6 and the flags' bit 0 is random."""

import struct

KINDS = 0x8C114274
_CALLS = [0]


def _next():
    """the call's number, 0 to 24 over the 25 calls"""
    _CALLS[0] += 1
    return (_CALLS[0] - 1) % 25


def loop_wrap_step(t):
    k = _next()
    t.ret = 'r0'
    if k % 5 == 0:
        # exact: the position lands on the run's end (count - 1) to the bit, so the test on it is checked
        count = t.u32(2, 40)
        speed = t.rng.randrange(-3, 4)
        t.poke32(KINDS + 4 * (k % 2), t.words([0, count, 0]))
        pos = t.bytes(struct.pack('<f', float(count - 1 - speed)))
        return [t.f(speed, speed), t.u32(0, 255), k % 2, pos]
    count = t.u32(1, 40) if k % 4 else t.u32(0, 0xFFFFFFFF)
    t.poke32(KINDS + 4 * (k % 2), t.words([0, count, 0]))
    pos = t.floats(1, 0, 40)
    return [t.f(-6, 6), t.u32(0, 255), k % 2, pos]
