"""tests for match/src/fig8_spins.c (tools/difftest.py; match/GUIDE.md says how they are written). The spin is noted with its
arguments (spin_create is a recorder: nine arguments, the last two from the stack); rand16 runs as the game's."""
import struct

from model import _Calls

SPIN_CREATE = 0x8C08D804


def fig8_spins(t):
    """a spin made at the controller's place: its offset, decay, stop byte and matrix from the controller's work (junk),
    the random angle under 0x8000 and the random turn noted"""
    t.ret = None
    _Calls(t).replace(SPIN_CREATE, 'ifffpppii', tag=1)
    r = t.rng
    w = bytearray(r.getrandbits(8) for _ in range(0x110))
    struct.pack_into('<2f', w, 0x18, r.uniform(-20, 20), r.uniform(-0.01, 0.01))
    w[0x14] = r.randrange(256)
    return [t.bytes(bytes(w))]
