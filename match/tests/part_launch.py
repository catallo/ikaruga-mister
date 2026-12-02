"""tests for match/src/part_launch.c (tools/difftest.py; match/GUIDE.md says how they are written). Deep: the makers'
callees part_b_make and part_c_make are recorders (they note what they were given and answer a made work, or 0);
part_vel_polar and the rest run as the game's code. The falling part's step calls nothing."""
import struct

from model import _Calls as _Base

SIGS = {'part_b_make': 'pi>p', 'part_c_make': 'pi>p'}


def _a(name):
    from main import _addr
    return _addr(name)


def _record(t):
    """an init record of 0x3C bytes: floats at +0x18 (speed) and +0x1C, kind at +0x39"""
    f = t.rng.uniform
    b = bytearray(t.rng.getrandbits(8) for _ in range(0x3C))
    struct.pack_into('<f', b, 0x18, f(-4, 4))
    struct.pack_into('<f', b, 0x1C, f(-4, 4))
    b[0x39] = t.rng.choice((0, 1, 2, 0xFF))
    return t.bytes(bytes(b))


def _made(t, work, extra_off):
    """a made work: junk after its 0x18-byte header, its room (0x40 bytes) right after the work, and the work's
    extra pointer at extra_off pointing to it"""
    w = t.buf(0x18 + work + 0x40) + 0x18
    t.poke32(w + extra_off, w + work)
    return w


def _calls(t, make, made, polar=False):
    """the make is a recorder (notes its size and src, answers made or 0); with polar, the velocity's chain is too:
    the matrix calls are recorders and polar_point gives the velocity chosen here (as polar_vel's test does)"""
    c = _Base(t)
    c.replace(_a(make), 'pi>p', ret=made, tag=1)
    if polar:
        c.replace(_a('njPushMatrixEx'), '', tag=2)
        c.replace(_a('njPopMatrixEx'), '', tag=3)
        words = [struct.unpack('<I', struct.pack('<f', t.rng.uniform(-6.0, 6.0)))[0] for _ in range(3)]
        c.replace(_a('polar_point'), 'fi-', tag=4, put=((1, words),))
    return c


def part_c_flight_make(t):
    t.ret = 'r0'
    src = _record(t)
    made = _made(t, 0x78, 0x74) if t.u32(0, 1) else 0
    _calls(t, 'part_c_make', made, polar=True)
    return [src]


def part_b_fall_make(t):
    src = _record(t)
    made = _made(t, 0x7C, 0x78) if t.u32(0, 1) else 0
    _calls(t, 'part_b_make', made)
    return [src]


def part_b_spin_make(t):
    t.ret = 'r0'
    src = _record(t)
    made = _made(t, 0x7C, 0x78) if t.u32(0, 1) else 0
    _calls(t, 'part_b_make', made, polar=True)
    return [src]


CASES = [(0, 0), (0, 119), (0, 120), (0, 121), (1, 0), (1, 359), (1, 360), (1, 361), (2, 0), (2, 1), (3, 0), (0, 420)]
_CASE = [0]


def part_b_fall_step(t):
    """a falling part's work: its state, place and speed, its timer and kind in its extra room. The state and timer
    cycle through CASES (every boundary of the step's tests, in 25 calls), the kind is random"""
    f = t.rng.uniform
    state, timer = CASES[_CASE[0] % len(CASES)]
    _CASE[0] += 1
    x = t.bytes(struct.pack('<BBH', t.rng.choice((0, 1, 2, 0xFF)), 0, timer))
    b = bytearray(t.rng.getrandbits(8) for _ in range(0x7C))
    struct.pack_into('<3f', b, 4, f(-30, 30), f(-40, 40), f(-3, 3))
    struct.pack_into('<3f', b, 0x10, f(-3, 3), f(-3, 3), f(-3, 3))
    b[0x68] = state
    struct.pack_into('<I', b, 0x78, x)
    t.ret = 'r0'
    return [t.bytes(bytes(0x18) + bytes(b)) + 0x18]


STAGE_POS = 0x8C1E7D64              # stage_pos (stage_state_q +0x40)
# (stage position, what the counter does: 'end' the task ends, 'hit' the count is at its interval, 'skip' it is not,
# bursts, side): every branch of the burst's update, the boundary at 10100 included
BURST_CASES = [(10101.0, 'end', 0, 0), (10100.0, 'hit', 0, 0), (10000.0, 'skip', 0, 1), (10000.0, 'hit', 0, 0),
               (10000.0, 'hit', 1, 1), (10000.0, 'hit', 2, 0), (10000.0, 'hit', 3, 1), (10100.5, 'end', 1, 0),
               (-5.0, 'skip', 2, 1), (10000.0, 'hit', 1, 0)]
_BCASE = [0]


def ship_burst_update(t):
    """a burst task's work: its side, team flag, interval, counter and pairs made; the stage position picks whether it
    ends. Its ship_part_make is a recorder: it notes the record's set fields and the owner (the work)"""
    t.ret = None
    pos, mode, bursts, side = BURST_CASES[_BCASE[0] % len(BURST_CASES)]
    _BCASE[0] += 1
    interval = 20 if t.u32(0, 3) else t.u32(1, 40)
    counter = interval if mode == 'hit' else (interval + t.u32(1, 9)) & 0xFFFF
    b = bytearray(t.rng.getrandbits(8) for _ in range(0x4C))
    struct.pack_into('<BB2xHHH2x', b, 0, side, t.u32(0, 1), interval, counter, bursts)
    struct.pack_into('<3f', b, 0x0C, *(t.rng.uniform(-30, 30) for _ in range(3)))
    t.pokef(STAGE_POS, pos)
    c = _Base(t)
    c.replace(_a('ship_part_make'), 'pp>p', tag=5,
              mem=((0, 1, 0, 0), (0, 1, 4, 0), (0, 1, 0x10, 0), (0, 1, 0x14, 0), (0, 1, 0x38, 0, 'b'),
                   (0, 1, 0x39, 0, 'b')))
    return [t.bytes(bytes(0x18) + bytes(b)) + 0x18]


def ship_burst_make(t):
    """a stage event's routine makes a ship burst: task_create (a recorder) answers a made work of 0x4C after its
    header, or 0; the burst's fields are set as the game sets them. The record's argument is not used."""
    made = 0
    if t.u32(0, 1):
        made = t.bytes(bytes(t.rng.getrandbits(8) for _ in range(0x18 + 0x4C))) + 0x18
    c = _Base(t)
    c.replace(_a('task_create'), 'ppii', ret=made, tag=1)
    t.ret = 'r0'
    return [t.u32(0, 0xFFFFFFFF)]
