"""tests for match/src/nj_3d_collide.c (tools/difftest.py; match/GUIDE.md says how they are written).

The spheres are made in four ways in turn: random floats (the squared distance's fmac rounds as the game's does, the
test allows for that); whole-number centres with a Pythagorean distance (the squared distance is exactly the square of
the radii's sum) with the radii summing to that distance (touching: 1), to it less one (apart: 0) or more (overlap: 1);
and the same with one centre nudged by a unit in its last place (the exact boundary's neighbours)."""
import struct

TRIPLES = [(3, 4, 0), (0, 0, 5), (1, 2, 2), (2, 2, 1), (2, 3, 6), (1, 4, 8), (4, 4, 7), (6, 6, 7), (2, 6, 9),
           (0, 3, 4), (1, 0, 0), (0, 0, 0)]
SUMS = {(3, 4, 0): 5, (0, 0, 5): 5, (1, 2, 2): 3, (2, 2, 1): 3, (2, 3, 6): 7, (1, 4, 8): 9, (4, 4, 7): 9,
        (6, 6, 7): 11, (2, 6, 9): 11, (0, 3, 4): 5, (1, 0, 0): 1, (0, 0, 0): 0}


def _ulp(x, d):
    """x moved by d units in its last place"""
    v = struct.unpack('<I', struct.pack('<f', x))[0] + d
    return struct.unpack('<f', struct.pack('<I', v & 0xFFFFFFFF))[0]


def njCollisionCheckSS(t):
    t.ret = 'r0'
    kind = t.rng.randrange(4)
    if kind == 0:
        a = [t.rng.uniform(-100.0, 100.0) for _ in range(3)] + [t.rng.uniform(0.0, 60.0)]
        b = [t.rng.uniform(-100.0, 100.0) for _ in range(3)] + [t.rng.uniform(0.0, 60.0)]
        return [t.values(a), t.values(b)]
    d = t.rng.choice(TRIPLES)
    sgn = [t.rng.choice((-1, 1)) for _ in range(3)]
    s = SUMS[d]
    off = t.rng.choice((0, 0, -1, 1))              # touching, or the radii one short or over
    ra = t.rng.randint(0, max(s, 0))
    a = [float(t.rng.randint(-50, 50)) for _ in range(3)] + [float(ra)]
    b = [a[i] + d[i] * sgn[i] for i in range(3)] + [float(s + off - ra)]
    if kind == 2:                                  # one centre a unit in its last place off the boundary
        i = t.rng.randrange(3)
        b[i] = _ulp(b[i], t.rng.choice((-1, 1)))
    return [t.values(a), t.values(b)]
