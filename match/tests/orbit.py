"""tests for match/src/orbit.c (tools/difftest.py; match/GUIDE.md says how they are written)"""
import itertools
import struct

from model import _Calls

FUN_8C09419C = 0x8C09419C

SIGS = {
    'task_end': 'p', 'FUN_8c094550': 'ip>i', 'wisp_aim_a': 'fipi', 'FUN_8c09419c': 'bi>p', 'orbit_place': 'p',
    'njCos': 'i>f',
}


def _parent(t, dying, kind):
    """a parent object: its task header (dying at +1), then its work (0x7C bytes: place at +4, kind at +0x69)"""
    h = bytearray(0x18)
    h[1] = dying
    b = bytearray(0x7C)
    struct.pack_into('<3f', b, 4, t.rng.uniform(-30, 30), t.rng.uniform(-40, 40), t.rng.uniform(-2, 2))
    b[0x69] = kind
    return t.bytes(bytes(h) + bytes(b)) + 0x18


def _sub(t, counter, parent, angle, speed):
    """an orbit's sub-struct (0x3C bytes): counter, parent, angle, centre, radius 12, speed"""
    b = bytearray(0x3C)
    struct.pack_into('<H', b, 2, counter)
    struct.pack_into('<I', b, 4, parent)
    struct.pack_into('<i', b, 8, angle)
    struct.pack_into('<3f', b, 0xC, t.rng.uniform(-20, 20), t.rng.uniform(-20, 20), t.rng.uniform(-2, 2))
    struct.pack_into('<f', b, 0x34, 12.0)
    struct.pack_into('<f', b, 0x38, speed)
    return t.bytes(bytes(b))


def _orbit(t, state, flags, sub, done=0):
    """an orbit's object: its task header, then its work (0x7C bytes; place, move, flags, state, sub at +0x78)"""
    h = bytearray(0x18)
    b = bytearray(0x7C)
    b[0] = done
    struct.pack_into('<3f', b, 4, t.rng.uniform(-30, 30), t.rng.uniform(-40, 40), t.rng.uniform(-2, 2))
    struct.pack_into('<2f', b, 0x10, t.rng.uniform(-1, 1), t.rng.uniform(-1, 1))
    b[0x2A] = flags
    b[0x68] = state
    struct.pack_into('<I', b, 0x78, sub)
    return t.bytes(bytes(h) + bytes(b)) + 0x18


def orbit_update(t):
    t.shallow = True
    t.ret = 'r0'
    state = t.rng.choice((0, 0, 1, 1, 1, 2, 2, 3))
    parent = _parent(t, t.rng.choice((0, 0, 1)), t.rng.choice((0, 1, 2, 3)))
    sub = _sub(t, t.rng.choice((0x7E, 0x7F, 0x7F, 0, 5, 0x100)), parent, t.u32(0, 0xFFFF),
               t.rng.choice((0.0, 0.2, 0.499, 0.5, 0.6)))
    return [_orbit(t, state, t.rng.choice((0, 1, 1)), sub, done=t.rng.choice((0, 0, 1)))]


def orbit_place(t):
    t.ret = None
    parent = _parent(t, 0, 0)
    sub = _sub(t, 0, parent, t.u32(0, 0xFFFF), 0.0)
    return [_orbit(t, 0, 0, sub)]


def orbit_make(t):
    """FUN_8c09419c is a recorder: it notes the record's first 6 words (its bytes past them are stack junk) and returns
    an object with its sub-struct"""
    t.ret = None
    obj = t.bytes(bytes(0x18) + bytes(0x7C)) + 0x18
    t.poke32(obj + 0x78, t.bytes(bytes(0x3C)))
    _Calls(t).replace(FUN_8C09419C, '-i>p', mem=((0, 6, 0, 4),), ret=obj, tag=4)
    parent = _parent(t, 0, t.u32(0, 3))
    return [t.u32(0, 3), parent, t.u32(0, 0xFFFF)]


def _arm_sub(t, round_, counter, swing, speed, cx, angle):
    """an arm's sub-struct (0x3C bytes): its rounds, counter, angle, centre, swing from and to, swing, radius, speed"""
    b = bytearray(0x3C)
    b[0] = round_
    struct.pack_into('<h', b, 2, counter)
    struct.pack_into('<i', b, 8, angle)
    struct.pack_into('<3f', b, 0xC, cx, t.rng.uniform(-20, 20), t.rng.uniform(-2, 2))
    struct.pack_into('<3f', b, 0x18, t.rng.uniform(-40, 40), t.rng.uniform(-40, 40), t.rng.uniform(-2, 2))
    struct.pack_into('<3f', b, 0x24, t.rng.uniform(-40, 40), t.rng.uniform(-40, 40), t.rng.uniform(-2, 2))
    struct.pack_into('<i', b, 0x30, swing)
    struct.pack_into('<f', b, 0x34, 3.5)
    struct.pack_into('<f', b, 0x38, speed)
    return t.bytes(bytes(b))


# (state, swing, counter, round, flags, speed, cx, done): each path of the update, both ways of its ifs
_ARM_CASES = (
    (0, 0x7F00, 0, 0, 0, 0.0, 5.0, 0),          # swing short of half way (no z, x)
    (0, 0x8000, 0, 0, 0, 0.0, -5.0, 0),         # swing past half way: x and z
    (0, 0xFF00, 0, 0, 1, 0.0, 5.0, 0),          # swing to the end
    (0, 0x10000, 0, 0, 0, 0.0, 5.0, 0),         # at the end, not done: state 1
    (0, 0x10000, 0, 0, 0, 0.0, 5.0, 1),         # at the end and done: returns 1
    (1, 0x10000, 0x20, 0, 0, 0.0, 5.0, 0),      # waiting, not yet past 0x20
    (1, 0x10000, 0x40, 0, 1, 0.0, -5.0, 0),     # waited: state 2
    (2, 0x10000, 0, 1, 0, 0.0, 5.0, 0),         # round's shot: none (flags 0, odd round)
    (2, 0x10000, 0, 1, 1, 0.0, 5.0, 0),         # shot, kind 0x11 (flags bit 0)
    (2, 0x10000, 0, 3, 1, 0.0, -5.0, 0),        # the same again, other side
    (2, 0x10000, 0, 0, 2, 0.0, 5.0, 0),         # shot by the flags' bit 1 (kind 0x22)
    (2, 0x10000, 0, 0, 0, 0.0, 5.0, 0),         # no shot: round even
    (2, 0x10000, 0, 2, 0, 0.0, 5.0, 0),         # no shot: round 2, its bit 1 set but bit 0 not
    (2, 0x10000, 0, 1, 2, 0.0, 5.0, 0),         # odd round and flags bit 1: the shot is turned off
    (2, 0x10000, 0x1F, 5, 0, 0.0, 5.0, 0),      # sixth round: state 3
    (2, 0x10000, 0x1F, 0, 3, 0.0, 5.0, 0),      # round over: state 1
    (2, 0x10000, 0x1E, 0, 0, 0.0, 5.0, 0),      # in the round
    (3, 0x10000, 0, 0, 0, 0.0, 5.0, 0),         # flies off: speed up, cx above 0
    (3, 0x10000, 0, 0, 0, 1.5, -5.0, 0),        # full speed, cx below 0
    (3, 0x10000, 0, 0, 0, 1.49, 0.0, 0),        # cx 0: the other side
    (4, 0x10000, 0, 0, 0, 0.0, 5.0, 0),         # no state of its own: only the place and the move
)
_ARM_N = itertools.count()          # the calls so far: the cases go round in turn (every case in any 19 calls)


def orbit_arm_update(t):
    """an arm's update in each state: swing in (state 0, the swing past 0x8000 and the end), wait (1), fire by
    rounds (2, the sixth round out), fly off (3, the speed up to 1.5 and past it, either side of the centre). The
    cases go round in turn, so the 25 calls run each of them (random choices miss some)"""
    t.shallow = True
    t.ret = 'r0'
    state, swing, counter, round_, flags, speed, cx, done = _ARM_CASES[next(_ARM_N) % len(_ARM_CASES)]
    sub = _arm_sub(t, round_, counter, swing, speed, cx, t.u32(0, 0xFFFF))
    return [_orbit(t, state, flags, sub, done=done)]


def orbit_arm_make(t):
    """an arm made from a record: the part (FUN_8c09419c) is a recorder that notes the record and gives back an
    object with its sub-struct; with no memory it gives 0"""
    t.ret = 'r0'
    rec = bytearray(0x3C)
    struct.pack_into('<3f', rec, 0x18, t.rng.uniform(-30, 30), t.rng.uniform(-20, 20), t.rng.uniform(-3, 3))
    rec[0x38] = t.u32(0, 3)
    rec[0x39] = t.u32(0, 255)
    rec_p = t.bytes(bytes(rec))
    obj = t.bytes(bytes(0x18) + bytes(0x7C)) + 0x18
    t.poke32(obj + 0x78, t.bytes(bytes(0x3C)))
    ret = 0 if t.rng.random() < 0.2 else obj
    _Calls(t).replace(FUN_8C09419C, 'pi>p', mem=((0, 15, 0, 4),), ret=ret, tag=4)
    return [rec_p]
