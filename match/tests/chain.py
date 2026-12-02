"""tests for match/src/chain.c (tools/difftest.py; match/GUIDE.md says how they are written). The ring's owner is
built here (its header, its place, its on flag, its turn); the chain's work is built with its boxes set up as
box_init leaves them. The task calls and the area adds are recorders (_Calls); the rotations and the boxes run deep."""
import struct

from model import _Calls

TASK_CREATE = 0x8C079314
TASK_END = 0x8C079474
AREA_ADD = 0x8C08B0A4
_CALLS = [0]


def _next():
    """which of the 25 calls this is"""
    _CALLS[0] += 1
    return _CALLS[0] % 25


def _work(t, n, dying=0, fields=()):
    """a task's work: its 0x18-byte header before it (dying at +1), n bytes of junk with the fields (offset, format,
    values) packed in; returns the work's address"""
    hdr = bytearray(0x18)
    hdr[1] = dying
    addr = t.bytes(bytes(hdr))
    b = bytearray(t.rng.getrandbits(8) for _ in range(n))
    for off, fmt, vals in fields:
        struct.pack_into(fmt, b, off, *vals)
    t.bytes(bytes(b))
    return addr + 0x18


def _owner(t, on, dying=0):
    """the ring's owner (its work with its header): on (+0x14), turn (+0x1C), its place (+0x54)"""
    return _work(t, 0x60, dying, fields=[
        (0x14, '<B', (on,)), (0x1C, '<i', (t.rng.randint(-0x8000, 0x7FFF),)),
        (0x54, '<3f', tuple(t.rng.uniform(-30, 30) for _ in range(3)))])


def _chain(t, base=None):
    """a chain's work (0x36C bytes): its owner, and its boxes set up as box_init leaves them (count, the points'
    pointer at each segment's points and at the outline's)"""
    hdr = bytearray(0x18)
    work = t.bytes(bytes(hdr)) + 0x18
    b = bytearray(t.rng.getrandbits(8) for _ in range(0x36C))
    struct.pack_into('<I', b, 0, base or 0)
    for i in range(14):
        pts = work + 4 + 0x20 * i
        struct.pack_into('<HH', b, 0x1C4 + 0x18 * i, 0, 4)
        struct.pack_into('<I', b, 0x1C4 + 0x18 * i + 0x14, pts)
        struct.pack_into('<8f', b, 4 + 0x20 * i, *(t.rng.uniform(-30, 30) for _ in range(8)))
    struct.pack_into('<HH', b, 0x354, 0, 8)
    struct.pack_into('<I', b, 0x354 + 0x14, work + 0x314)
    struct.pack_into('<16f', b, 0x314, *(t.rng.uniform(-30, 30) for _ in range(16)))
    t.bytes(bytes(b))
    return work


# -- chain_update -----------------------------------------------------------------------------------------------
def chain_update(t):
    t.ret = None
    k = _next() - 1
    c = _Calls(t)
    c.replace(TASK_END, 'p')
    c.replace(AREA_ADD, 'pp')
    owner = _owner(t, 0 if k % 5 == 3 else 1, dying=1 if k % 5 == 4 else 0)
    return [_chain(t, owner)]


# -- chain_make -------------------------------------------------------------------------------------------------
def chain_make(t):
    t.ret = None
    k = _next() - 1
    arm = t.buf(0x36C)
    c = _Calls(t)
    c.replace(TASK_CREATE, 'ppii>p', ret=0 if k % 6 == 5 else arm)
    owner = _owner(t, 1)
    return [owner]
