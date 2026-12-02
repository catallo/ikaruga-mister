"""tests for match/src/falling_b.c (tools/difftest.py; match/GUIDE.md says how they are written). part_b_make is a
recorder (it notes the record's first words and its room, and answers a made work, or 0); falling_b_step runs alone on a
part's work: its place below and above 0, its culled byte set and not."""
import struct

from model import _Calls

PART_B_MAKE = 0x8C09419C
_CALLS = [0]


def _next():
    """the call's number, 0 to 24 over the 25 calls"""
    _CALLS[0] += 1
    return (_CALLS[0] - 1) % 25


def _made(t):
    """a made family B work: its header (0x18) and 0x7E bytes of junk (0x7C and the room of 2)"""
    b = bytearray(t.rng.getrandbits(8) for _ in range(0x18 + 0x7E))
    return t.bytes(bytes(b)) + 0x18


def falling_b_make(t):
    t.ret = None
    k = _next()
    made = _made(t) if k % 3 else 0
    c = _Calls(t)
    c.replace(PART_B_MAKE, 'pi', ret=made, tag=1, mem=[(0, 8, 0, 4), (0, 1, 0x39, 1, 'b')])
    src = bytearray(t.rng.getrandbits(8) for _ in range(0x3A))
    struct.pack_into('<2f', src, 0x18, t.rng.uniform(-6, 6), t.rng.uniform(-3, 3))
    src[0x39] = (k // 3) % 2
    return [t.bytes(bytes(src))]


def falling_b_step(t):
    """a part: place y below 0 (culled or not) and above, its culled byte (0 or not), its velocity"""
    k = _next()
    w = bytearray(t.rng.getrandbits(8) for _ in range(0x7C))
    f = t.rng.uniform
    y = 0.0 if k % 5 == 4 else (-1, 1)[k % 2] * f(0.5, 3)    # exactly 0 now and then: below or at 0 is the edge
    struct.pack_into('<f', w, 8, y)
    w[0] = (0, 1, 1)[k % 3]
    struct.pack_into('<f', w, 0x14, f(-2, 2))
    t.ret = 'r0'
    return [t.bytes(bytes(0x18) + bytes(w)) + 0x18]
