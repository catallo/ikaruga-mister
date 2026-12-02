"""tests for match/src/fall_part.c (tools/difftest.py; match/GUIDE.md says how they are written). part_c_make is a
recorder (it notes the record's first words and answers a made work, or 0); fall_step runs alone on a part's work:
its place below and above 0, its culled byte set and not."""
import struct

from model import _Calls as _Base


def _a(name):
    from main import _addr
    return _addr(name)


def _made(t):
    """a made family C work: its header (0x18) and 0x7C bytes of junk"""
    b = bytearray(t.rng.getrandbits(8) for _ in range(0x18 + 0x7C))
    return t.bytes(bytes(b)) + 0x18


def fall_make(t):
    made = _made(t) if t.u32(0, 1) else 0
    c = _Base(t)
    c.replace(_a('part_c_make'), 'pi', ret=made, tag=1, mem=[(0, 6, 0, 4)])
    t.ret = 'r0'
    return [t.buf(0x18), 0]


def fall_step(t):
    """a part: place y below 0 (culled or not) and above, its culled byte (0 or not), its velocity y"""
    n = t.u32(0, 3)
    w = bytearray(t.rng.getrandbits(8) for _ in range(0x7C))
    f = t.rng.uniform
    y = 0.0 if n % 5 == 4 else (-1, 1)[n % 2] * f(0.5, 3)    # exactly 0 now and then: below or at 0 is the edge
    struct.pack_into('<f', w, 8, y)
    w[0] = (0, 1, 1)[n % 3]
    struct.pack_into('<f', w, 0x14, f(-2, 2))
    t.ret = 'r0'
    return [t.bytes(bytes(0x18) + bytes(w)) + 0x18]
