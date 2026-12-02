"""tests for match/src/shot_fly.c (tools/difftest.py; match/GUIDE.md says how they are written). The pieces' and the
flying shots' makers (6DF8, the task maker, flak_make, task_end) are replaced by recorders (model.py's _Calls) that
note their arguments and give back what the test chooses: a piece's work, or 0 for no room."""
import struct

from model import _Calls

TASK_CREATE, TASK_END = 0x8C079314, 0x8C079474
PIECE_MAKE = 0x8C0A6DF8             # FUN_8c0a6df8: a piece's task (6CA4 and 6BF8; work 0xF4 + extra)
FLAK_MAKE = 0x8C0A6B54              # flak_make
PART_MAKE, PART_SETUP = 0x8C093C3C, 0x8C093C5C     # part_make, part_setup (body.c)
HIT_MARKER_MAKE = 0x8C0A68F0        # hit_marker_make (shot_fx.c)
PIECE_POINTS = 0x8C0E86C8           # the piece's eight box points (DAT_8c0e86c8), poked to distinct values
G_FRAME_RUN = 0x8C174E04            # g_frame_run
STAGE_SETTING = 0x8C174E18          # the stage setting byte (DAT_8c174e18)

UNREACHED = {}


def _f(x):
    return struct.unpack('<I', struct.pack('<f', x))[0]


def _blob(t, n, fields=()):
    """n bytes of junk (the same in both runs) with fields (offset, format, values) set; returns its address"""
    b = bytearray(t.rng.getrandbits(8) for _ in range(n))
    for off, fmt, vals in fields:
        struct.pack_into(fmt, b, off, *vals)
    return t.bytes(bytes(b))


def _edge(t, lo, hi):
    """a float near the field's edges or between them"""
    return t.rng.choice((lo, hi, 0.0, t.rng.uniform(lo, hi), t.rng.uniform(lo, hi)))


def piece_move(t):
    rng = t.rng
    kill = t.u32(0, 1)
    x = _edge(t, -40.0, 40.0)
    y = _edge(t, -50.0, 40.0)
    vx = rng.choice((0.0, 0.5, -0.5, 5.0, -5.0, rng.uniform(-3, 3)))
    if t.u32(0, 2) == 0:                    # exactly on a side, and on the floor: the tests are strict
        x = rng.choice((-34.5, 34.5))
        vx = 0.0
    elif t.u32(0, 1):
        y = -45.0
    vy = rng.choice((0.0, -0.5, 0.5, 5.0, -5.0, rng.uniform(-3, 3)))
    p = _blob(t, 0x40, [(0, '<B', (kill,)), (4, '<2f', (x, y)), (0x10, '<2f', (vx, vy))])
    t.ret = 'r0'
    return [p]


def _piece_room(t):
    """the piece maker's answer: a piece's work (0x100 bytes of junk) or 0 when there is no room"""
    return _blob(t, 0x100) if t.u32(0, 3) else 0


def piece_make_fly(t):
    c = _Calls(t)
    spec = _blob(t, 0x40, [(0x18, '<3f', (t.rng.uniform(-3, 3), t.rng.uniform(-3, 3), t.rng.uniform(-3, 3)))])
    c.replace(PIECE_MAKE, 'pi', _piece_room(t), mem=[(0, 4, 0xC, 4)])
    t.ret = 'r0'
    return [spec]


def piece_make_glow(t):
    c = _Calls(t)
    spec = _blob(t, 0x40, [(0x38, '<B', (t.rng.getrandbits(8),))])
    c.replace(PIECE_MAKE, 'pi', _piece_room(t), mem=[(0, 4, 0xC, 4)])
    c.replace(FLAK_MAKE, 'piii', 0)
    t.ret = 'r0'
    return [spec, t.rng.choice((0, 0x80, 0x80, 0xFF, 1))]


def shot_fly_make(t):
    c = _Calls(t)
    rng = t.rng
    flags = t.rng.getrandbits(8)
    spec = _blob(t, 0x40, [(4, '<f', (rng.uniform(-40, 40),)), (0x18, '<f', (rng.uniform(-5, 5),)),
                           (0x1C, '<f', (rng.uniform(-5, 5),)), (0x38, '<BBB', (flags, rng.getrandbits(8),
                                                                              rng.getrandbits(8)))])
    work = t.buf(0x60) if t.u32(0, 4) else 0
    c.replace(TASK_CREATE, 'ppii', work)
    return [spec]


def shot_fly_update(t):
    c = _Calls(t)
    rng = t.rng
    keys, frame = rng.choice(((0x0100, 0x0001), (0x0100, 0x0002), (0, 0), (0xFFFE, 0x0001), (0x0203, 0x0404),
                              (0x0F0F, 0x0010), (0x0003, 0x0010)))
    flags = rng.choice((0, 0x02, 0x04, 0x06, 0x80, 0x81, 0x07, 0x00, rng.getrandbits(8)))
    y = _edge(t, -50.0, -40.0)
    speed = rng.choice((0.0, -1.0, 1.0, -0.25, 3.0, rng.uniform(-4, 4)))
    t.poke32(G_FRAME_RUN, frame)
    w = _blob(t, 0x4C, [(0, '<B', (t.u32(0, 1),)), (1, '<B', (flags,)), (4, '<H', (keys,)),
                        (8, '<f', (speed,)), (0xC, '<f', (rng.uniform(-40, 40),)), (0x10, '<f', (y,)),
                        (0x24, '<f', (rng.uniform(-2, 2),)), (0x44, '<B', (rng.getrandbits(8),))])
    c.replace(PIECE_MAKE, 'pi', _piece_room(t), mem=[(0, 4, 0xC, 4)])
    c.replace(FLAK_MAKE, 'piii', 0)
    c.replace(TASK_END, 'p', 0)
    return [w]


_CALLS = [0]


def shot_flares_make(t):
    c = _Calls(t)
    rng = t.rng
    _CALLS[0] += 1
    n = _CALLS[0]
    # every kind 0 to 10 in turn, by the call count, so that each is met in the 25 calls (kind 1 and 2 on both sides of
    # the stage setting: 0 on the even calls (the other side's flak not made), 1 to 3 on the odd ones; the task's
    # answer, a pointer or none, on the odd calls: kind 6 is met with each)
    kind = n % 11
    spec = _blob(t, 0x40, [(0x38, '<BBB', (rng.getrandbits(8), kind, rng.getrandbits(8)))])
    t.poke8(STAGE_SETTING, 0 if n % 2 == 0 else rng.choice((1, 2, 3)))
    c.replace(PIECE_MAKE, 'pi', _piece_room(t), mem=[(0, 4, 0xC, 4)])
    c.replace(FLAK_MAKE, 'piii', 0)
    c.replace(TASK_CREATE, 'ppii', t.buf(0x20) if n % 2 else 0)
    t.ret = 'r0'
    return [spec]


def piece_make_fall(t):
    c = _Calls(t)
    rng = t.rng
    spec = _blob(t, 0x40, [(0x18, '<3f', (rng.uniform(-3, 3), rng.uniform(-3, 3), rng.uniform(-3, 3))),
                           (0x38, '<B', (rng.getrandbits(8),))])
    t.poke8(STAGE_SETTING, rng.choice((0, 1, 2, 3)))
    c.replace(PIECE_MAKE, 'pi', _piece_room(t), mem=[(0, 4, 0xC, 4)])
    c.replace(FLAK_MAKE, 'piii', 0)
    t.ret = 'r0'
    return [spec]


def piece_fall(t):
    w = _blob(t, 0x40, [(0, '<B', (t.u32(0, 1),)), (4, '<2f', (_edge(t, -40.0, 40.0), _edge(t, -50.0, 40.0))),
                        (0x10, '<2f', (t.rng.uniform(-3, 3), t.rng.uniform(-3, 3)))])
    t.ret = 'r0'
    return [w]


def piece_make(t):
    c = _Calls(t)
    rng = t.rng
    for i in range(8):                  # the game's own points are alike in pairs: distinct values show each copy
        t.pokef(PIECE_POINTS + 4 * i, rng.uniform(-40.0, 40.0))
    flags = rng.choice((0, 1, 2, 3, 0x80, 0x81, 0x82, 0x83, rng.getrandbits(8)))
    spec = _blob(t, 0x40, [(0x20, '<i', (rng.randint(-0x8000, 0x8000),)), (0x38, '<B', (flags,))])
    c.replace(TASK_CREATE, 'ppii', _piece_room(t))
    c.replace(PART_MAKE, 'ppiip', 0)
    c.replace(PART_SETUP, 'ppiip', 0)
    c.replace(HIT_MARKER_MAKE, 'ppppf', 0)
    t.ret = 'r0'
    return [spec, rng.choice((0, 8))]

