"""tests for match/src/object.c (tools/difftest.py; match/GUIDE.md says how they are written)"""
import struct

CAM = 0x8C1E7E90
# the parts' count is a count of list entries: the game's float of it is negative only at 2^31 or more (a list of
# 2^31 entries of 8 bytes cannot be in memory)
UNREACHED = {'obj_bounds': 'the count (of list entries) as a float is negative only from 2^31 on: no list that size'}
SIGS = {
    'njPushMatrixEx': '', 'njPopMatrixEx': '', 'njTranslateEx': 'p', 'njRotateX': 'pi', 'njRotateY': 'pi',
    'njRotateZ': 'pi', 'njScaleEx': 'p', 'model_draw': 'ii>i',
}


def obj_draw_parts(t):
    t.shallow = True
    n = t.rng.choice((0, 1, 2, 3))
    b = bytearray()
    for _ in range(n):
        b += struct.pack('<I3f3i3f', t.rng.getrandbits(32), *[t.rng.uniform(-30, 30) for _ in range(3)],
                         *[t.rng.randint(-360, 360) for _ in range(3)], *[t.rng.uniform(0.5, 2) for _ in range(3)])
    p = t.bytes(bytes(b)) if n else t.bytes(bytes(0x28))
    return [p, n]


def obj_in_view(t):
    """a box in view (1), or out by its depth, its x or its y (0), each side of the signs"""
    t.ret = 'r0'
    cam = bytearray(t.rng.getrandbits(8) for _ in range(0xA8))
    dist = t.rng.randint(-600, 600)
    struct.pack_into('<i', cam, 8, dist)                          # dist
    t.poke32(CAM, t.bytes(bytes(cam)))
    f = t.rng.uniform
    r = f(0, 80)
    sx, sy, sz = (t.rng.choice((-1, 1)) for _ in range(3))
    mode = t.rng.choice((0, 0, 1, 2, 3, 4, 5, 6))
    x, y = f(-0.9, 0.9) * (r + 27.5), f(-0.9, 0.9) * (r + 37.5)
    z = -dist + f(-0.9, 0.9) * r
    if mode == 1:
        z = -dist + sz * (r + f(0.5, 200))
    elif mode == 2:
        x = sx * (r + 27.5 + f(0.5, 100))
    elif mode == 3:
        y = sy * (r + 37.5 + f(0.5, 100))
    if mode >= 4:       # exactly on an edge (whole numbers, exact in single precision): in view, the edge counted
        r = float(t.rng.randint(0, 80))
        x, y, z = float(t.rng.randint(-40, 40)), float(t.rng.randint(-40, 40)), float(-dist)
        if mode == 4:
            z = r - dist
        elif mode == 5:
            x = sx * (r + 27.5)
        else:
            y = sy * (r + 37.5)
    box = t.bytes(struct.pack('<4f', x, y, z, r))
    return [box]


HITPLACES = 0x8C1FDED4          # hit_place_next: the next free place block (a pointer)
CAM_DIST = 0x8C1E7E90


def _parts(t, n):
    """a list of n parts: the first kind 0 or 1 (a point's address, or an integer), the others any of the four;
    the last one ends the list (bit 7). Returns the list's address (0 for n 0)"""
    if n == 0:
        return 0
    b = bytearray()
    for i in range(n):
        k = t.rng.choice((0, 1)) if i == 0 else t.rng.choice((0, 1, 1, 2, 3))
        if k == 1:
            data = t.floats(4, -40, 40)
        elif k == 0:
            data = t.rng.randint(-20000, 20000) & 0xFFFFFFFF
        else:
            data = 0
        kind = k | (0x80 if i == n - 1 else 0)
        b += struct.pack('<II', kind, data)
    return t.bytes(bytes(b))


def _bounds(t, parts, n_junk=True):
    """a bounds (0x18 bytes) with junk in its fields and the list at parts"""
    b = bytearray(t.rng.getrandbits(8) for _ in range(0x18))
    struct.pack_into('<I', b, 0x14, parts)
    return bytes(b)


def _places(t, k=8):
    """the place pool: hit_place_next made to point at k blank places"""
    p = t.buf(0x10 * k)
    t.poke32(HITPLACES, p)
    return p


def _camera(t):
    """the camera's work: its distance (+8) set at random, the rest junk"""
    cam = bytearray(t.rng.getrandbits(8) for _ in range(0xA8))
    struct.pack_into('<i', cam, 8, t.rng.randint(-600, 600))
    t.poke32(CAM_DIST, t.bytes(bytes(cam)))


def obj_bounds(t):
    b = t.bytes(_bounds(t, _parts(t, t.rng.choice((1, 2, 3, 4)))))
    return [b]


def obj_init(t):
    o = t.buf(0x40)
    parts1 = _parts(t, t.rng.choice((0, 1, 2, 3)))
    parts2 = _parts(t, t.rng.choice((0, 0, 1, 3)))
    return [o, t.u32(0, 255), t.u32(0, 0xFFFF), t.u32(0, 0xFFFF), parts1, parts2]


def obj_make(t):
    """the work's records: some used, some free (hit_new takes the first free one, or 0xFF when none is)"""
    full = t.u32(0, 3) == 0
    for i in range(200):
        t.poke8(0x8C1FDED8 + 0x20 * i, 1 if full else (1 if t.rng.random() < 0.8 else 0))
    work = t.bytes(bytes(0x18)) + 0x18
    o = t.buf(0x40)
    return [work, o, t.u32(0, 255), t.u32(0, 0xFFFF), t.u32(0, 0xFFFF),
            _parts(t, t.rng.choice((0, 1, 2))), _parts(t, t.rng.choice((0, 0, 2)))]


def obj_part_places(t):
    b = t.bytes(_bounds(t, _parts(t, t.rng.choice((1, 2, 3, 4)))))
    out = t.buf(8)
    _places(t)
    return [b, out]


def obj_places(t):
    """a bounds of 0 to 4 parts (with the centre's place made for two or more), kind 0x100 skipping the view
    test on one call in four; the camera's view decides the rest"""
    _camera(t)
    _places(t)
    n = t.rng.choice((0, 1, 2, 3, 4))
    parts = _parts(t, n)
    b = bytearray(_bounds(t, parts))
    struct.pack_into('<I', b, 0, n)
    for i in range(3):
        struct.pack_into('<f', b, 4 + 4 * i, t.rng.uniform(-40, 40))
    struct.pack_into('<f', b, 0x10, t.rng.uniform(0, 80))
    kind = 0x100 if t.rng.random() < 0.25 else t.u32(0, 0x3F)
    return [kind, t.bytes(bytes(b)), t.buf(8)]
