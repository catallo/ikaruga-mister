"""tests for match/src/ring_wave.c (tools/difftest.py; match/GUIDE.md says how they are written). Each ring is made by
wave_create, which runs for real (its vertices from syMalloc, which the test's allocator serves); the object's work is
junk, with the places the rings take in it (+0x11C, +0x68) as any floats; the speed is any float."""


def ring_wave_a(t):
    t.ret = None
    return [t.buf(0x140), t.f(0.5, 60.0)]


def ring_wave_b(t):
    t.ret = None
    return [t.buf(0x140), t.f(0.5, 60.0)]


def ring_wave_c(t):
    t.ret = None
    return [t.buf(0x80)]
