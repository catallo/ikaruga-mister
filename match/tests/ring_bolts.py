"""tests for match/src/ring_bolts.c (tools/difftest.py; match/GUIDE.md says how they are written). The ring's work (0xA0
bytes) is made here with its state, frame count, angle, spin, phase and speed terms; polar_point and bolt_aim_b are
recorders (_Calls): polar_point gives its place (three floats) and bolt_aim_b notes its speed, its p3, its place and
its angle. rand16 and __l_divs run as the game's. A count of 0 would divide by zero: it is 1 to 8 (8 at the start)."""
import struct

from model import _Calls

SIGS = {}
POLAR_POINT, BOLT_AIM_B = 0x8C0796E0, 0x8C0913E4
RAND_SEED = 0x8C174E90          # rand16's state: poked, so the start's odd and even spins both come up

FRAMES = (0, 4, 8, 0x100, 0x474, 0x475, 0x476, 0x101, 0x3FC, 0x2001)
MULS = (0.025, 0.0003, 0.0, -0.1, 0.02)
ADDS = (0.425, 0.572, 0.6, 0.1, 0.0)


def ring_bolts_update(t):
    c = _Calls(t)
    words = [struct.unpack('<I', struct.pack('<f', t.rng.uniform(-6.0, 6.0)))[0] for _ in range(3)]
    c.replace(POLAR_POINT, 'fi-', tag=1, put=((1, words),))
    c.replace(BOLT_AIM_B, 'fi-i', tag=2, mem=((1, 3, 0, 4),))
    t.ret = None
    t.poke32(RAND_SEED, t.rng.getrandbits(32))
    b = bytearray(t.rng.getrandbits(8) for _ in range(0xA0))
    struct.pack_into('<H', b, 0x64, t.rng.choice(FRAMES))
    struct.pack_into('<2f', b, 0x68, t.rng.uniform(-30, 30), t.rng.uniform(-40, 40))
    b[0x86] = t.rng.choice((0, 1, 1, 1, 2))
    struct.pack_into('<ii', b, 0x88, t.rng.randint(-0x8000, 0x8000), t.rng.randint(-0x800, 0x800))
    struct.pack_into('<H', b, 0x90, t.rng.randrange(4))
    struct.pack_into('<ff', b, 0x94, t.rng.choice(MULS), t.rng.choice(ADDS))
    struct.pack_into('<i', b, 0x9C, t.rng.randint(1, 8))
    return [t.bytes(bytes(b))]
