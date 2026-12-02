"""tests for match/src/satellite.c (tools/difftest.py; match/GUIDE.md says how they are written). The sines and
cosines are the game's own (run deep); the parent is a made struct: its angle, radius and place random."""
import struct


def satellite_place(t):
    par = bytearray(t.rng.getrandbits(8) for _ in range(0x64))
    f = t.rng.uniform
    struct.pack_into('<I', par, 0x18, t.rng.getrandbits(32))
    struct.pack_into('<f', par, 0x20, f(-60, 60))
    struct.pack_into('<3f', par, 0x40, f(-200, 200), f(-200, 200), f(-200, 200))
    parent = t.bytes(bytes(par))
    sat = bytearray(t.rng.getrandbits(8) for _ in range(0x80))
    struct.pack_into('<I', sat, 0x7C, parent)
    sat[0x69] = t.rng.getrandbits(8)
    t.ret = None
    return [t.bytes(bytes(sat))]
