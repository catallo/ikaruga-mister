"""tests for match/src/boss2_part_timed.c (tools/difftest.py; match/GUIDE.md says how they are written). The part's
maker (boss2_part_make) is a recorder that notes its spec and gives back a work whose track block (+0x88) the test
has set up; the routine's own writes to the work and its track block are compared."""
import struct

from model import _Calls
from common import ARENA

BOSS2_PART_MAKE = 0x8C0AA570
SIGS = {'boss2_part_make': 'pi>p'}
_CALLS = [0]


def _next():
    """which of the 25 calls this is"""
    _CALLS[0] += 1
    return _CALLS[0] % 25


def _work(t):
    """a boss2 part's work: its 0x18-byte header before it, its track block at +0x88 (junk); returns the work"""
    base = t.bytes(bytes(t.rng.getrandbits(8) for _ in range(0x18 + 0x88 + 12)))
    struct.pack_into('<I', t.mem, base - ARENA + 0x18 + 0x84, base + 0x18 + 0x88)
    return base + 0x18


def boss2_part_timed_make(t):
    t.ret = 'r0'
    k = _next() - 1
    work = _work(t)
    c = _Calls(t)
    c.replace(BOSS2_PART_MAKE, 'pi>p', ret=0 if k % 6 == 5 else work)
    spec = bytearray(t.rng.getrandbits(8) for _ in range(0x40))
    struct.pack_into('<f', spec, 0x18, t.rng.uniform(-3, 3))
    return [t.bytes(bytes(spec))]
