"""tests for match/src/ring_fall.c (tools/difftest.py; match/GUIDE.md says how they are written). part_b_make is a
recorder (it notes the record's first words and answers a made work with its room, or 0); the ring's places run as the
game's code; ring_step runs with its area_burst_step (the probe, the burst and the sound are recorders). The
ring's room: its centre, angle and wobble from the call."""
import struct

from model import _Calls as _Base

SETTING = 0x8C174E18
FRAME_TIME = 0x8C200DF4            # DAT_8c200df4: the frame's time (outside the program image: poked)
_CALLS = [0]


def _next():
    _CALLS[0] += 1
    return _CALLS[0] % 25


def _a(name):
    from main import _addr
    return _addr(name)


def _made(t, extra_size):
    """a made family B work: its header (0x18) and 0x7C bytes of junk, its extra pointer at +0x78 to a room"""
    b = bytearray(t.rng.getrandbits(8) for _ in range(0x18 + 0x7C))
    struct.pack_into('<I', b, 0x18 + 0x78, t.buf(extra_size))
    return t.bytes(bytes(b)) + 0x18


def _calls(t, made):
    c = _Base(t)
    c.replace(_a('part_b_make'), '-i', ret=made, tag=1, mem=[(0, 6, 0, 4), (0, 1, 0x38, 4, 'b')])
    return c


def _room(t, n, angle=None, wobble=None):
    """a ring's room (0x14 bytes): its centre, its angle and its wobble, all chosen by the call"""
    f = t.rng.uniform
    b = bytearray(t.rng.getrandbits(8) for _ in range(0x14))
    struct.pack_into('<3f', b, 0, f(-40, 40), f(-40, 40), f(-3, 3))
    struct.pack_into('<II', b, 0xC, t.rng.getrandbits(32) if angle is None else angle,
                     t.rng.getrandbits(32) if wobble is None else wobble)
    return b


def _matrix(t):
    """the matrix calls are recorders (the matrix stack is the same in both runs); polar_point runs as the game's code"""
    c = _Base(t)
    c.replace(_a('njPushMatrixEx'), '', tag=4)
    c.replace(_a('njPopMatrixEx'), '', tag=5)
    c.replace(_a('njUnitMatrix'), 'i', tag=6)
    return c


def ring_place(t):
    """a ring part's place: its angle (any), its wobble (any, so the width's cosine is both signs), its last place"""
    _matrix(t)
    b = bytearray(t.rng.getrandbits(8) for _ in range(0x18 + 0x7C))
    room = _room(t, 0x14, wobble=t.rng.choice((None, 0x4000, 0xC000)))
    if t.u32(0, 1):
        struct.pack_into('<2f', room, 0, 0.0, 0.0)        # the centre at 0: a zero's sign shows
    struct.pack_into('<I', b, 0x78, t.bytes(bytes(room)))
    struct.pack_into('<3f', b, 4, *(t.rng.uniform(-40, 40) for _ in range(3)))
    t.ret = 'r0'
    return [t.bytes(bytes(0x18) + bytes(b)) + 0x18]


def ring_step(t):
    """a ring part: its centre below -47.5 or above, culled or not; its centre above or under 40 after the fall"""
    n = _next()
    c = _matrix(t)
    c.replace(_a('area_probe'), 'p', ret=n % 2, tag=1)
    c.replace(_a('kill_burst'), 'fippi', ret=0, tag=2, mem=[(1, 3, 0, 4), (2, 3, 0, 4)])
    c.replace(_a('snd_shot_play'), 'pi', ret=0, tag=3, mem=[(0, 3, 0, 4)])
    f = t.rng.uniform
    b = bytearray(t.rng.getrandbits(8) for _ in range(0x18 + 0x7C))
    b[0] = (0, 1)[n % 2]
    struct.pack_into('<H', b, 0x28, (0x0080, 0x0000)[(n // 2) % 2] | t.rng.getrandbits(8) & 0x7F)
    k = t.rng.choice((0.25, 0.5, 0.125))              # exact: the centre plus it can be exactly 40
    t.pokef(FRAME_TIME, k)
    room = _room(t, 0x14, wobble=t.rng.choice((0, 0x3F80, 0x7F00)))
    struct.pack_into('<f', room, 4, (-60.0, 60.0, 20.0, -46.9, 40.0 - k)[n % 5] if n % 7 else f(-50, 50))
    struct.pack_into('<I', b, 0x78, t.bytes(bytes(room)))
    t.ret = 'r0'
    return [t.bytes(bytes(0x18) + bytes(b)) + 0x18]


def ring_make(t):
    """a ring from a record: the byte +0x3F (0 or not) and the stage setting (0 or not), the byte +0x39 (the angle from
    the record or rand16); each part made (or not) with its room; the record's place its centre"""
    f = t.rng.uniform
    made = _made(t, 0x14) if t.u32(0, 1) else 0
    _calls(t, made)
    _matrix(t)
    b = bytearray(t.rng.getrandbits(8) for _ in range(0x40))
    struct.pack_into('<3f', b, 0, f(-40, 40), f(-40, 40), f(-20, 20))
    struct.pack_into('<I', b, 0x10, t.rng.getrandbits(32))
    b[0x39] = t.rng.choice((0, 1, 2))
    b[0x3F] = t.rng.choice((0, 0, 1))
    t.poke8(SETTING, (0, 0, 1, 2)[_next() % 4])
    return [t.bytes(bytes(b))]
