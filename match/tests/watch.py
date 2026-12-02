"""tests for match/src/watch.c (tools/difftest.py; match/GUIDE.md says how they are written)"""
import struct

from model import _Calls

COUNTS, WORKS = 0x8C1FFDE4, 0x8C1FFDE8
TASK_CREATE = 0x8C079314
SIGS = {'task_create': 'ppii>p', 'task_end': 'p'}


def _work(t, dying=0):
    """a task's work (its 0x18-byte header before it, its dying byte at +1): returns the work's address"""
    hdr = bytearray(0x18)
    hdr[1] = dying
    addr = t.bytes(bytes(hdr))
    t.bytes(bytes(0x10))
    return addr + 0x18


def _slots(t, counts):
    """the four counts (poked), and the works of each slot"""
    for s, n in enumerate(counts):
        t.poke8(COUNTS + s, n)
        for i in range(n):
            t.poke32(WORKS + 0x400 * s + 4 * i, t.rng.getrandbits(32) | 0x8C000000)


def watch_add(t):
    _slots(t, [t.u32(0, 5) for _ in range(4)])
    work = 0 if t.u32(0, 4) == 0 else t.rng.getrandbits(32) | 0x8C000000
    return [t.u32(0, 7), work]


def watch_remove(t):
    _slots(t, [t.u32(0, 5) for _ in range(4)])
    return [t.u32(0, 3), t.u32(0, 6)]


def watch_update(t):
    counts = [t.u32(0, 4) for _ in range(4)]
    for s, n in enumerate(counts):
        t.poke8(COUNTS + s, n)
        for i in range(n):
            t.poke32(WORKS + 0x400 * s + 4 * i, _work(t, dying=t.u32(0, 1)))
    return [0]


def watch_create_q(t):
    if t.u32(0, 1):
        _Calls(t).replace(TASK_CREATE, 'ppii>p', ret=0)      # no memory: no reaper
    return []


def watch_count(t):
    _slots(t, [t.u32(0, 9) for _ in range(4)])
    return [t.u32(0, 3)]
