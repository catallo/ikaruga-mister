"""tests for match/src/wheel_fire.c (tools/difftest.py; match/GUIDE.md says how they are written). A shot's part (PartB
or PartC) and its track are built here: the work with junk around it and its header before it, the track a block of
its own that its extra pointer names. The parent is the wheel's place (x, y at +0x2C). Each routine's cases come from the
call's number, so every branch runs in the 25 calls."""
import struct

from model import _Calls as _Base

SIGS = {'aim_beyond': 'fp>i', 'aim_angle': 'ip>i', 'wisp_aim_a': 'fipi'}
PART_C_STEP = 0x8C0BBDBC           # any game address for a step pointer (it is only stored)
WOBBLE_STEP = 0x8C0BBF9C
ORB_CHOICE = 0x8C174E18            # DAT_8c174e18: the orb's colour index (a byte)
_CALLS = [0]


def _a(name):
    from main import _addr
    return _addr(name)


def _next():
    """which of the 25 calls this is (so each case runs at least once, whatever the random numbers)"""
    _CALLS[0] += 1
    return _CALLS[0] % 25


def _parent(t, inside=True):
    """the wheel: its place at +0x2C (x, y, z); inside the box or not"""
    b = bytearray(0x40)
    x = t.rng.uniform(-30, 30) if inside else t.rng.choice((-1, 1)) * t.rng.uniform(33, 60)
    y = t.rng.uniform(-40, 40) if inside else t.rng.choice((-1, 1)) * t.rng.uniform(43, 70)
    struct.pack_into('<3f', b, 0x2C, x, y, t.rng.uniform(-2, 2))
    return t.bytes(bytes(b))


def _track(t, parent, angle, speed, radius, travel=0, timer=0, fire=0, side=0, home=0.0, amp=0, phase=0):
    """a shot's track (0x28 bytes): the parent, timer, fire frame, side, home, amplitude, phase, radius, angle, speed,
    travel"""
    b = bytearray(0x28)
    struct.pack_into('<I', b, 0, parent)
    struct.pack_into('<HH', b, 4, timer & 0xFFFF, fire & 0xFFFF)
    b[8] = side
    struct.pack_into('<f', b, 0xC, home)
    struct.pack_into('<i', b, 0x10, amp)
    struct.pack_into('<i', b, 0x14, phase)
    struct.pack_into('<f', b, 0x18, radius)
    struct.pack_into('<i', b, 0x1C, angle)
    struct.pack_into('<i', b, 0x20, speed)
    struct.pack_into('<i', b, 0x24, travel)
    return t.bytes(bytes(b))


def _part(t, n, pos, track, step, team=0, flags=0, state=0, extra_at=0x78):
    """a part's work of n bytes (junk round its fields): its place, its team at +0x2A, its step, its track at extra_at,
    its flags and its state (+0x68), with its task header before it"""
    b = bytearray(t.rng.getrandbits(8) for _ in range(n))
    struct.pack_into('<3f', b, 4, *pos)
    struct.pack_into('<3f', b, 0x10, t.rng.uniform(-1, 1), t.rng.uniform(-1, 1), t.rng.uniform(-1, 1))
    b[0x2A] = team
    if n > 0x68:
        b[0x68] = state
    if n > 0x6B:
        b[0x6B if extra_at == 0x74 else 0x69] = flags
    if n >= extra_at + 4:
        struct.pack_into('<I', b, 0x70 if extra_at == 0x74 else 0x74, step)
        struct.pack_into('<I', b, extra_at, track)
    t.bytes(bytes(0x18))
    return t.bytes(bytes(b))


def _pos(t, inside, k=None):
    """a place: inside the box (x 31.5, y 41.5), or outside it by one edge: k 0 x past 31.5, 1 x under -31.5, 2 y past
    41.5, 3 y under -41.5 (the other coordinate inside), so each edge's test runs by itself"""
    x, y = t.rng.uniform(-31, 31), t.rng.uniform(-41, 41)
    if not inside:
        k = t.rng.randrange(4) if k is None else k
        if k < 2:
            x = (1 if k == 0 else -1) * t.rng.uniform(32, 60)
        else:
            y = (1 if k == 2 else -1) * t.rng.uniform(42, 70)
    return (x, y, 0.0)


def _travel(n):
    """the travel the shot has so far, by the call's number: under 0x8000, past it inside or outside the box, past 0x10000"""
    return (0x1000, 0x7F00, 0x8800, 0x8800, 0x11000, 0x12800, 0x10001, 0x7000)[n % 8]


def _speed(t, n):
    """a speed by the call's number: positive, negative or 0"""
    return (0x2000, -0x2000, 0x0800, -0x0100, 1, 0, 0x3000, -0x3000)[(n // 2) % 8]


def wheel_orb_make(t):
    t.ret = None
    n = _next()
    t.poke8(ORB_CHOICE, t.rng.choice((0, 1, 2)))
    parent = _parent(t)
    return [parent, n & 1, t.u32(0, 0xFFFF), t.rng.choice((0, 1, 2, 5, 11, 12, -1, -3)) & 0xFF]


def wheel_place(t):
    t.ret = None
    n = _next()
    parent = _parent(t)
    track = _track(t, parent, t.u32(0, 0xFFFF), 0, t.rng.uniform(-9, 9))
    work = _part(t, 0x68, _pos(t, n % 2 == 0), track, 0, extra_at=0x78)
    return [work, track]


def wheel_aim_step(t):
    t.ret = 'r0'
    n = _next()
    c = _Base(t)
    c.replace(_a('aim_beyond'), 'fp>i', ret=(n >> 2) & 1, tag=4)     # 1: the ship is beyond 225: fire
    c.replace(_a('aim_angle'), 'ip>i', ret=t.u32(0, 0xFFFF), tag=5)
    c.replace(_a('wisp_aim_a'), 'fipi', tag=6)
    parent = _parent(t)
    fire = t.u32(0, 0x20)
    timer = fire if (n % 4) < 3 else fire + 1
    speed = _speed(t, n)
    track = _track(t, parent, t.u32(0, 0xFFFF), speed, t.rng.uniform(0, 30), travel=_travel(n), timer=timer,
                   fire=fire)
    work = _part(t, 0x7C, _pos(t, (n // 4) % 2 == 0, n % 4), track, 0, team=(n // 8) & 1 | ((n // 16) & 1) << 1,
                 extra_at=0x78)
    return [work]


def wheel_aim_make(t):
    t.ret = None
    n = _next()
    parent = _parent(t)
    return [t.f(0.0, 30.0), (n >> 1) & 0xFF, parent, t.u32(0, 0xFFFF), _speed(t, n) & 0xFFFFFFFF, t.u32(0, 0x40)]


def wheel_spin_step(t):
    t.ret = 'r0'
    n = _next()
    parent = _parent(t)
    track = _track(t, parent, t.u32(0, 0xFFFF), _speed(t, n), t.rng.uniform(0, 30), travel=_travel(n))
    work = _part(t, 0x78, _pos(t, (n // 3) % 2 == 0, n % 4), track, 0, extra_at=0x74)
    return [work]


def wheel_part_make(t):
    t.ret = 'r0'
    n = _next()
    parent = _parent(t)
    return [t.f(0.0, 30.0), PART_C_STEP, t.u32(0, 255), parent, t.u32(0, 0xFFFF), _speed(t, n) & 0xFFFFFFFF,
            n & 1]


def wheel_spin_fire(t):
    t.ret = None
    n = _next()
    parent = _parent(t)
    return [t.u32(0, 255), parent, t.u32(0, 0xFFFF), _speed(t, n) & 0xFFFFFFFF, t.f(0.0, 30.0)]


# (state, phase, side, travel, inside the box): every branch of the wobbling shot's step, in 25 calls
WOBBLE_CASES = [(0, 0, 0, 0x1000, True), (0, 0, 1, 0x7F00, True), (0, 0, 0, 0x9000, True), (0, 0, 1, 0x9000, True),
                (0, 0, 0, 0x9000, False), (0, 0, 1, 0x11000, True), (1, 0x7E00, 0, 0x9000, True),
                (1, 0x7E00, 1, 0x9000, True), (1, 0x7F00, 1, 0x9000, True), (1, 0x7FF0, 0, 0x9000, True),
                (1, 0x0100, 1, 0x9000, True), (1, 0x7000, 0, 0x9000, False), (1, 0x7000, 1, 0x11000, True),
                (1, 0x7000, 0, 0x8800, True), (1, 0x8000, 1, 0x1000, True), (2, 0x8000, 0, 0x9000, True),
                (2, 0x8000, 1, 0x9000, True), (2, 0x9000, 0, 0x9000, True), (2, 0x9000, 1, 0x9000, True),
                (2, 0x8000, 1, 0x7000, True), (2, 0x8000, 0, 0x9000, False), (2, 0x8000, 0, 0x11000, True),
                (1, 0x0000, 0, 0x7F00, True), (0, 0, 1, 0x8800, False), (1, 0x7E00, 1, 0x8800, False),
                (1, 0x7DFF, 0, 0x9000, True)]


def wheel_wobble_step(t):
    t.ret = 'r0'
    n = _next()
    parent = _parent(t)
    state, phase, side, travel, inside = WOBBLE_CASES[(n - 1) % len(WOBBLE_CASES)]
    amp = t.rng.choice((-3000, -1, 0, 1, 1500, 0x3000))
    track = _track(t, parent, t.u32(0, 0xFFFF), _speed(t, n), t.rng.uniform(0, 30), travel=travel,
                   side=side, home=t.rng.uniform(0, 20), amp=amp, phase=phase)
    work = _part(t, 0x78, _pos(t, inside), track, 0, state=state, extra_at=0x74)
    return [work]


def wheel_wobble_fire(t):
    t.ret = None
    n = _next()
    parent = _parent(t)
    return [(n >> 1) & 1, t.u32(0, 255), parent, t.u32(0, 0xFFFF), _speed(t, n) & 0xFFFFFFFF, t.f(0.0, 30.0)]
