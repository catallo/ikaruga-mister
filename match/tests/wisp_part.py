"""tests for match/src/wisp_part.c (tools/difftest.py; match/GUIDE.md says how they are written). A wisp part is a
PartB (0x7C bytes, its header before it) with its extra room (8 bytes: a float, then the count at +4). part_b_make,
aim_angle and wisp_aim_a are recorders (model.py's _Calls): they note their arguments and give back what the test
chooses (a work, the aim angle). The steps run as the game's own code would."""
import struct

from model import _Calls

_CALLS = {}


def _next(name):
    """the number of this call of the routine's test, from 0 (each case of its list runs in turn)"""
    _CALLS[name] = _CALLS.get(name, 0) + 1
    return _CALLS[name] - 1

PART_B_MAKE, AIM_ANGLE, WISP_AIM_A = 0x8C09419C, 0x8C094550, 0x8C091748


def _blob(t, n, fields=()):
    """n bytes of junk (the same in both runs) with fields (offset, format, values) set; returns its address"""
    b = bytearray(t.rng.getrandbits(8) for _ in range(n))
    for off, fmt, vals in fields:
        struct.pack_into(fmt, b, off, *vals)
    return t.bytes(bytes(b))


def _partb(t, state, count, team=None, turn=None, x=None, vy=None):
    """a PartB with its header before it: culled junk (0 or not), its place and velocity, its state at +0x68, its team
    byte (+0x2A), its extra room (a float at +0 (turn), the count at +4), made by the test; returns its address"""
    rng = t.rng
    turn_v = turn if turn is not None else rng.choice((-0.002, 0.002, 0.5))
    extra = _blob(t, 8, [(0, '<f', (turn_v,)), (4, '<H', (count,))])
    b = bytearray(rng.getrandbits(8) for _ in range(0x7C))
    b[0] = rng.choice((0, 0, 1))
    struct.pack_into('<3f', b, 4, x if x is not None else rng.choice((-30.0, -2.0, 0.0, 2.0, 30.0)),
                     rng.uniform(-30, 30), rng.uniform(-3, 3))
    struct.pack_into('<3f', b, 0x10, rng.uniform(-1, 1), vy if vy is not None else rng.uniform(-1, 1), 0.0)
    b[0x2A] = team if team is not None else rng.getrandbits(8)
    b[0x68] = state
    struct.pack_into('<I', b, 0x78, extra)
    t.bytes(bytes(0x18))
    return t.bytes(bytes(b))


def _room(t, n_extra=8):
    """part_b_make's answer: a fresh PartB (junk, its header before it) or 0 when there is no room"""
    return _partb(t, 0, 0) if t.u32(0, 3) else 0


# the cases of each step, by the call's number (each runs in turn, so all of them run in the 25 calls):
# (state, count, vy) for the rise step; (state, count) for the others
FIRE_CASES = ((0, 0), (0, 119), (0, 50), (1, 14), (1, 15), (1, 60), (1, 31), (2, 5), (3, 0))
RISE_CASES = ((0, 79, 0.0), (0, 3, 0.0), (1, 0, -0.005), (1, 0, -0.5), (2, 15, 0.0), (2, 60, 0.0), (2, 4, 0.0),
              (3, 0, 0.0))
ARC_CASES = ((0, 59), (0, 3), (1, 0), (1, 32), (1, 90), (1, 50), (1, 91), (2, 0))


def _case(t, name, cases):
    """the case of this call: the calls go through the cases in turn"""
    return cases[_next(name) % len(cases)]


def wisp_fire_step(t):
    c = _Calls(t)
    c.replace(AIM_ANGLE, 'ip', t.u32(0, 0xFFFF))
    c.replace(WISP_AIM_A, 'fipi')
    state, count = _case(t, 'wisp_fire_step', FIRE_CASES)
    w = _partb(t, state, count)
    t.ret = 'r0'
    return [w]


def wisp_x_step(t):
    w = _partb(t, 0, 0)
    t.ret = 'r0'
    return [w]


def wisp_rise_step(t):
    c = _Calls(t)
    c.replace(AIM_ANGLE, 'ip', t.u32(0, 0xFFFF))
    c.replace(WISP_AIM_A, 'fipi')
    state, count, vy = _case(t, 'wisp_rise_step', RISE_CASES)
    w = _partb(t, state, count, vy=vy)
    t.ret = 'r0'
    return [w]


def wisp_arc_step(t):
    c = _Calls(t)
    c.replace(AIM_ANGLE, 'ip', t.u32(0, 0xFFFF))
    c.replace(WISP_AIM_A, 'fipi')
    state, count = _case(t, 'wisp_arc_step', ARC_CASES)
    w = _partb(t, state, count)
    t.ret = 'r0'
    return [w]


def wisp_fire_make(t):
    c = _Calls(t)
    c.replace(PART_B_MAKE, 'pi', _room(t))
    return [t.bytes(bytes(t.rng.getrandbits(8) for _ in range(0x40)))]


def wisp_x_make(t):
    c = _Calls(t)
    c.replace(PART_B_MAKE, 'pi', _room(t))
    return [t.bytes(bytes(t.rng.getrandbits(8) for _ in range(0x40)))]


def wisp_rise_make(t):
    c = _Calls(t)
    c.replace(PART_B_MAKE, 'pi', _room(t))
    return [t.bytes(bytes(t.rng.getrandbits(8) for _ in range(0x40)))]


def wisp_arc_make(t):
    c = _Calls(t)
    c.replace(PART_B_MAKE, 'pi', _room(t))
    return [t.bytes(bytes(t.rng.getrandbits(8) for _ in range(0x40)))]
