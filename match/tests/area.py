"""tests for match/src/area.c (tools/difftest.py; match/GUIDE.md says how they are written)"""
import struct

from common import ARENA

AREA_ENTRIES, AREA_COUNT = 0x8C1FF7D8, 0x8C1FFDD8
SIGS = {'njSin': 'i>f', 'njCos': 'i>f'}


def _area(t, n, verts=None):
    """an area's work (0x18 bytes): flags, count, box, verts (made here unless given); returns its address"""
    if verts is None:
        verts = t.buf(8 * n)
    box = [t.rng.uniform(-8.0, 0.0), t.rng.uniform(-8.0, 0.0), t.rng.uniform(0.0, 8.0), t.rng.uniform(0.0, 8.0)]
    b = struct.pack('<HH', t.u32(0, 1), n) + struct.pack('<4f', *box) + struct.pack('<I', verts)
    return t.bytes(b)


def _poly(t, n):
    """n vertices round the origin, in order: a convex-ish outline (a random angle each, sorted)"""
    import math
    angs = sorted(t.rng.uniform(0, 2 * math.pi) for _ in range(n))
    r = [t.rng.uniform(2.0, 7.0) for _ in range(n)]
    xs = []
    for a, rr in zip(angs, r):
        xs += [rr * math.cos(a), rr * math.sin(a)]
    return t.bytes(struct.pack('<%df' % (2 * n), *xs))


def area_rotate(t):
    n = t.u32(1, 6)
    src = t.floats(2 * n, -8.0, 8.0)
    verts = t.buf(8 * n)
    a = _area(t, n, verts)
    t.ret = None
    return [a, src, t.u32(0, 0xFFFF) if t.u32(0, 1) else t.u32(0, 0xFFFFFFFF)]


def area_add(t):
    pos = t.floats(2, -20.0, 20.0)
    a = _area(t, t.u32(3, 5))
    t.poke8(AREA_COUNT, t.u32(0, 254))
    return [pos, a]


def area_test(t):
    n = t.u32(3, 6)
    verts = _poly(t, n)
    origin = t.floats(2, -3.0, 3.0)
    pt = t.values([t.rng.uniform(-9.0, 9.0), t.rng.uniform(-9.0, 9.0)])
    if t.u32(0, 3) == 0:                    # the point on the first vertex: its closing edge's cross is 0
        origin = t.values([0.0, 0.0])
        o = verts - ARENA
        pt = t.bytes(bytes(t.mem[o:o + 8]))
    a = t.bytes(struct.pack('<HH', t.u32(0, 1), n) + struct.pack('<4f', -8.0, -8.0, 8.0, 8.0)
                + struct.pack('<I', verts))
    t.ret = 'r0'
    return [a, origin, pt]


def area_probe(t):
    t.ret = 'r0'
    n = t.u32(0, 3)
    for i in range(n):
        t.poke32(AREA_ENTRIES + 12 * i, t.floats(2, -3.0, 3.0))
        n_v = t.u32(3, 5)
        t.poke32(AREA_ENTRIES + 12 * i + 8, _area_full(t, n_v, _poly(t, n_v)))
    t.poke8(AREA_COUNT, n)
    return [t.values([t.rng.uniform(-6.0, 6.0), t.rng.uniform(-6.0, 6.0)])]


def _area_full(t, n, verts):
    """an area of n vertices whose box is wide: its outline decides"""
    return t.bytes(struct.pack('<HH', t.u32(0, 1), n) + struct.pack('<4f', -9.0, -9.0, 9.0, 9.0)
                   + struct.pack('<I', verts))


def area_clear(t):
    t.poke8(AREA_COUNT, t.u32(0, 255))
    t.ret = None
    return []
