"""tests for match/src/fall_spark.c (tools/difftest.py; match/GUIDE.md says how they are written). A falling spark is a
family C part's work (0x78 bytes) with its extra (a float) at +0x74. part_c_make is a recorder (it notes its arguments and
answers a work the test made, or 0). The step runs for real: below 0 and above, culled and not. Its rot_z is an integer
that the game adds to with a fused multiply-add (fmac), which our compiler never makes: the test allows for it."""
import struct

from model import _Calls

PART_C_MAKE = 0x8C094414
SIGS = {'part_c_make': 'pi>p'}
_CALLS = [0]


def _next():
    """which of the 25 calls this is (0 to 24, in order)"""
    _CALLS[0] += 1
    return (_CALLS[0] - 1) % 25


def _spark(t, culled, y, vel, rot_z):
    """a family C part's work (0x78 bytes, junk where not set) with its extra (a float) at +0x74: returns its address"""
    b = bytearray(t.rng.getrandbits(8) for _ in range(0x78))
    b[0] = culled
    struct.pack_into('<3f', b, 4, t.rng.uniform(-30, 30), y, t.rng.uniform(-2, 2))
    struct.pack_into('<3f', b, 0x10, *vel)
    struct.pack_into('<i', b, 0x24, rot_z)
    struct.pack_into('<I', b, 0x74, t.bytes(struct.pack('<f', t.rng.uniform(-0.2, 0.2))))
    return t.bytes(bytes(b))


def fall_spark_step(t):
    t.ret = 'r0'
    k = _next()
    y, culled = ((40.0, 0), (10.0, 0), (30.0, 1), (30.0, 0), (0.0, 0), (0.0, 1), (-8.0, 1), (-8.0, 0), (20.0, 1))[k % 9]
    vel = (t.rng.uniform(-1, 1), t.rng.uniform(-1, 1), t.rng.uniform(-1, 1))
    return [_spark(t, culled, y, vel, t.rng.randint(-0x4000, 0x4000))]


def fall_spark_make(t):
    t.ret = 'r0'
    k = _next()
    spec = bytearray(t.rng.getrandbits(8) for _ in range(0x40))
    struct.pack_into('<3f', spec, 0x18, t.rng.uniform(-2, 2), t.rng.uniform(-2, 2), 0.0)
    struct.pack_into('<f', spec, 0x20, t.rng.uniform(-0.2, 0.2))
    work = t.bytes(bytes(t.rng.getrandbits(8) for _ in range(0x78)))
    t.poke32(work + 0x74, t.bytes(bytes(8)))
    c = _Calls(t)
    c.replace(PART_C_MAKE, 'pi>p', ret=0 if k % 4 == 3 else work)
    return [t.bytes(bytes(spec))]
