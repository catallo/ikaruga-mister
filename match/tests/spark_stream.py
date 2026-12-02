"""tests for match/src/spark_stream.c (tools/difftest.py; match/GUIDE.md says how they are written). The emitter's record and
work, the part (a PartA with its 12 bytes of room), the stage's flags and the difficulty are built here. The callees that touch
the game's other work are recorders (_Calls): part_a_make answers a made part or 0, task_create a made work or 0, aim_angle,
aim_player_index and aim_beyond answer chosen values (aim_beyond 0 for 33 tries forces the no-part path), spark_stream_part
is recorded when the emitter calls it. rand_f, njSin, njCos, polar_point, the matrix calls and spark_rise_make run as the game's."""
import struct

from model import _Calls as _Base

SHIPS = 0x8C1E7E88                      # ships_q: the two ships' Player pointers
STAGE_FLAGS6 = 0x8C1E7D50               # stage_state_q.flags[6] (DAT_8c1e7d50): bit 2 halves the counts
DIFFICULTY = 0x8C174E18                 # DAT_8c174e18: 0 is normal play
_CALLS = {}


def _a(name):
    from main import _addr
    return _addr(name)


def _next(name):
    _CALLS[name] = _CALLS.get(name, 0) + 1
    return _CALLS[name] % 25


def _ship(t):
    """a ship's Player (0x134 bytes): its place (+0x60) with the y at +0x64 set"""
    b = bytearray(t.rng.getrandbits(8) for _ in range(0x134))
    struct.pack_into('<3f', b, 0x60, t.rng.uniform(-30, 30), t.rng.uniform(-40, 40), t.rng.uniform(-2, 2))
    t.bytes(bytes(0x18))
    return t.bytes(bytes(b))


def _ships(t):
    for p in range(2):
        t.poke32(SHIPS + 4 * p, _ship(t))


def _part(t, state, count, culled=None, len_=None, angle=None):
    """a PartA (0x7C bytes, its header before it): state at +0x68, flags, culled, place and speed set; its room (12 bytes)
    at +0x78 with the count, angle and length"""
    b = bytearray(t.rng.getrandbits(8) for _ in range(0x7C))
    struct.pack_into('<3f', b, 4, t.rng.uniform(-30, 30), t.rng.uniform(-40, 40), t.rng.uniform(-2, 2))
    struct.pack_into('<3f', b, 0x10, t.rng.uniform(-1, 1), t.rng.uniform(-1, 1), t.rng.uniform(-1, 1))
    b[0] = culled if culled is not None else t.rng.choice((0, 0, 1))
    b[0x68] = state
    b[0x69] = t.rng.getrandbits(8)
    struct.pack_into('<H', b, 0x28, t.rng.getrandbits(16))
    room = bytearray(t.rng.getrandbits(8) for _ in range(12))
    struct.pack_into('<H', room, 0, count)
    struct.pack_into('<i', room, 4, angle if angle is not None else t.rng.randint(-0x8000, 0x8000))
    struct.pack_into('<f', room, 8, len_ if len_ is not None else t.rng.uniform(0.0, 0.7))
    struct.pack_into('<I', b, 0x78, t.bytes(bytes(room)))
    t.bytes(bytes(0x18))
    return t.bytes(bytes(b))


# the part's step cases: (state, count, culled, len): each branch both ways over the 25 calls
PART_CASES = [
    (0, 5, 0, 0.0), (0, 31, 0, 0.0), (0, 32, 0, 0.0), (0, 40, 0, 0.0),
    (1, 3, 0, 0.0), (1, 31, 0, 0.0), (1, 32, 0, 0.0), (1, 40, 0, 0.0),
    (2, 0, 0, 0.1), (2, 0, 0, 0.65), (2, 0, 0, 0.7),
    (3, 0, 0, 0.0), (3, 0, 1, 0.0), (4, 0, 0, 0.0),
]


def spark_stream_part_step(t):
    t.ret = 'r0'
    _CALLS['step'] = _CALLS.get('step', 0) + 1
    st, count, culled, ln = PART_CASES[_CALLS['step'] % len(PART_CASES)]
    c = _Base(t)
    c.replace(_a('aim_angle'), 'ip', ret=t.u32(0, 0x8000), tag=1)
    c.replace(_a('njPushMatrixEx'), '', tag=2)
    c.replace(_a('njPopMatrixEx'), '', tag=3)
    return [_part(t, st, count, culled=culled, len_=ln)]


def spark_stream_part_init(t):
    t.ret = None
    _CALLS['init'] = _CALLS.get('init', 0) + 1
    ang = t.u32(0, 0x8000)
    kind = _CALLS['init'] % 2
    buf = t.buf(0x18 + 0x28) + 0x18
    c = _Base(t)
    c.replace(_a('aim_angle'), 'ip', ret=ang, tag=1)
    c.replace(_a('task_create'), 'ppii', ret=buf, tag=2)
    part = _part(t, 0, 0)
    init = t.bytes(bytes(0x3C))
    t.poke8(init + 0x38, kind)
    return [part, init]


def spark_stream_part(t):
    t.ret = 'r0'
    _CALLS['part'] = _CALLS.get('part', 0) + 1
    made = 0 if _CALLS['part'] % 5 == 4 else _part(t, 0, 0)
    c = _Base(t)
    c.replace(_a('part_a_make'), 'pi', ret=made, tag=1)
    c.replace(_a('spark_stream_part_init'), 'pp', tag=2)
    init = t.bytes(bytes(0x3C))
    t.poke8(init + 0x38, _CALLS['part'] % 2)
    return [init]


def spark_stream_make(t):
    """the record (0x3C bytes): the limit float (+0x18), the counts (+0x39, +0x3A), the mode (+0x3B), the turn and angle
    (+0x0C, +0x10), the kind (+0x38); the difficulty poked: normal or not; the emitter's task made or 0"""
    t.ret = 'r0'
    _CALLS['make'] = _CALLS.get('make', 0) + 1
    k = _CALLS['make']
    rec = bytearray(t.rng.getrandbits(8) for _ in range(0x3C))
    struct.pack_into('<f', rec, 0x18, float(t.rng.randint(0, 300)))
    rec[0x39] = t.rng.randint(0, 255)
    rec[0x3A] = t.rng.randint(0, 255)
    rec[0x3B] = k % 3
    rec[0x38] = k % 2
    struct.pack_into('<ii', rec, 0x0C, t.rng.randint(-0x8000, 0x8000), t.rng.randint(-0x800, 0x800))
    t.poke8(DIFFICULTY, 0 if k % 4 else 1)
    made = 0 if k % 7 == 6 else t.buf(0x18 + 0x54) + 0x18
    c = _Base(t)
    c.replace(_a('task_create'), 'ppii', ret=made, tag=1)
    return [t.bytes(bytes(rec))]


def spark_stream_update(t):
    """an emitter (0x54 bytes, header before it): its mode, frame, count, limit, n, batch and angle set; the flag 4 on or
    off; the ships and the aims: aim_beyond 0 for the whole run of a batch (the no-part path) or 1"""
    t.ret = None
    _CALLS['update'] = _CALLS.get('update', 0) + 1
    k = _CALLS['update']
    _ships(t)
    t.poke8(STAGE_FLAGS6, 4 if (k // 2) % 2 else 0)
    b = bytearray(t.rng.getrandbits(8) for _ in range(0x54))
    b[0x00] = k % 3
    count = 6 + k % 15                                   # 6 to 20: over 16 ends an emitter past its limit
    b[0x06] = count - 2 if k % 4 == 3 else count - 1     # frame: one short of the count (its frame goes up to it) or two
    b[0x07] = 3                                          # spread_b: the count comes down to it
    b[0x08] = count
    b[0x0A] = 0 if k % 2 else 1                          # batch: every other batch is the aim one (mode 0)
    struct.pack_into('<H', b, 2, 0 if k % 2 else 60)     # n: past the limit or not
    struct.pack_into('<H', b, 4, 50)                     # limit
    struct.pack_into('<i', b, 0x0C, t.rng.randint(-0x8000, 0x8000))
    struct.pack_into('<i', b, 0x10, t.rng.randint(-0x800, 0x800))
    t.bytes(bytes(0x18))
    work = t.bytes(bytes(b))
    c = _Base(t)
    c.replace(_a('aim_player_index'), 'p', ret=k % 2, tag=1)
    c.replace(_a('aim_beyond'), 'fp', ret=0 if (k // 3) % 2 == 0 else 1, tag=2)
    c.replace(_a('spark_stream_part'), 'p', ret=0, tag=3)
    c.replace(_a('task_end'), 'p', tag=4)
    return [work]
