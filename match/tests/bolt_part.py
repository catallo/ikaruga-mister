"""tests for match/src/bolt_part.c (tools/difftest.py; match/GUIDE.md says how they are written). A bolt part is the
work of FUN_8c0d4908's task (0x94 bytes and its header; its count is a 2-byte room at +0x90). FUN_8c0d4908 (the maker's
task), bolt_aim_b and aim_angle are recorders (model.py's _Calls): they note their arguments and give back what the
test chooses. The steps run as the game's own code would."""
import struct

from model import _Calls

FUN_8C0D4908, BOLT_AIM_B, AIM_ANGLE = 0x8C0D4908, 0x8C0913E4, 0x8C094550
CASES_SHOT = ((0, 0), (0, 59), (0, 10), (1, 2), (1, 3), (1, 40), (2, 0), (3, 0))
CASES_SWAY = ((0, 5, 0.5), (0, 5, -0.5), (0, 100, 0.0), (1, 0, 0.005), (1, 0, 0.5), (2, 3, 0.0), (2, 2, 0.0),
              (2, 59, 0.0), (2, 63, 0.0), (3, 0, 0.0))
CASES_RISE = ((0, -0.01), (0, -0.5), (0, -0.04), (1, 0.0))
_CALLS = {}


def _next(name):
    """the number of this call of the routine's test, from 0 (each case of its list runs in turn)"""
    _CALLS[name] = _CALLS.get(name, 0) + 1
    return _CALLS[name] - 1


def _blob(t, n, fields=()):
    """n bytes of junk (the same in both runs) with fields (offset, format, values) set; returns its address"""
    b = bytearray(t.rng.getrandbits(8) for _ in range(n))
    for off, fmt, vals in fields:
        struct.pack_into(fmt, b, off, *vals)
    return t.bytes(bytes(b))


def _bolt(t, phase, count, vy=None, x=None, fired=None):
    """a bolt part's work (0x94 bytes, its header before it): the place (x, y, z), velocity (vy), the aim angle at
    +0x20, the team byte (+0x2A), the phase (+0x6A), the flags and unk_6c junk, the count's room at +0x90"""
    rng = t.rng
    room = _blob(t, 2, [(0, '<H', (count,))])
    b = bytearray(rng.getrandbits(8) for _ in range(0x94))
    struct.pack_into('<3f', b, 4, x if x is not None else rng.choice((-5.0, 5.0, -30.0, 30.0)),
                     rng.uniform(-30, 30), rng.uniform(-3, 3))
    struct.pack_into('<3f', b, 0x10, rng.uniform(-1, 1), vy if vy is not None else rng.uniform(-1, 1), 0.0)
    struct.pack_into('<I', b, 0x20, rng.randrange(0x10000))
    b[0x2A] = rng.getrandbits(8)
    b[0x68] = fired if fired is not None else rng.choice((0, 1))
    b[0x6A] = phase
    b[0x6B] = rng.choice((0, 1))
    struct.pack_into('<I', b, 0x90, room)
    t.bytes(bytes(0x18))
    return t.bytes(bytes(b))


def _maker(t, c, maker_ret):
    """FUN_8c0d4908 makes the task (its work or 0 when there is no room); returns the source record"""
    c.replace(FUN_8C0D4908, 'pi', maker_ret)
    return _blob(t, 0x40)


def bolt_shot_step(t):
    c = _Calls(t)
    c.replace(BOLT_AIM_B, 'fipi')
    phase, count = CASES_SHOT[_next('bolt_shot_step') % len(CASES_SHOT)]
    w = _bolt(t, phase, count)
    t.ret = 'r0'
    return [w]


def bolt_shot_make(t):
    c = _Calls(t)
    return [_maker(t, c, _bolt(t, 0, 0) if t.u32(0, 3) else 0)]


def bolt_sway_step(t):
    c = _Calls(t)
    c.replace(BOLT_AIM_B, 'fipi')
    c.replace(AIM_ANGLE, 'ip', t.u32(0, 0xFFFF))
    phase, count, vy = CASES_SWAY[_next('bolt_sway_step') % len(CASES_SWAY)]
    w = _bolt(t, phase, count, vy=vy)
    t.ret = 'r0'
    return [w]


def bolt_sway_make(t):
    c = _Calls(t)
    return [_maker(t, c, _bolt(t, 0, 0) if t.u32(0, 3) else 0)]


def bolt_rise_step(t):
    phase, vy = CASES_RISE[_next('bolt_rise_step') % len(CASES_RISE)]
    w = _bolt(t, phase, 0, vy=vy)
    t.ret = 'r0'
    return [w]


def bolt_rise_make(t):
    c = _Calls(t)
    return [_maker(t, c, _bolt(t, 0, 0) if t.u32(0, 3) else 0)]
