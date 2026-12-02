"""tests for match/src/shower.c (tools/difftest.py; match/GUIDE.md says how they are written). part_b_make is a recorder
(it notes the record's first words and answers a made work, or 0); shower_step runs with its area_burst_step (the area
probe, the burst and the sound are recorders); the grid runs shower_make as the game's code. The stage setting 8C174E18
is poked 0 or not, so both team byte forms run."""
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
    if extra_size:
        struct.pack_into('<I', b, 0x18 + 0x78, t.buf(extra_size))
    return t.bytes(bytes(b)) + 0x18


def _calls(t, made):
    """part_b_make is a recorder: it notes the first six words of the record given and answers the made work or 0"""
    c = _Base(t)
    c.replace(_a('part_b_make'), '-i', ret=made, tag=1, mem=[(0, 6, 0, 4), (0, 1, 0x38, 4, 'b')])
    return c


def _record(t, size):
    """an init record of size bytes: floats x, y, z, the speed at +0x18 and +0x1C, the team byte at +0x38"""
    f = t.rng.uniform
    b = bytearray(t.rng.getrandbits(8) for _ in range(size))
    struct.pack_into('<3f', b, 0, f(-40, 40), f(-40, 40), f(-20, 20))
    struct.pack_into('<2f', b, 0x18, f(-4, 4), f(-4, 4))
    return b


def shower_step(t):
    """a shower: its culled byte (0 or not), its place below 0 or not, its velocity; the area probe answers 0 or 1"""
    n = _next()
    c = _Base(t)
    c.replace(_a('area_probe'), 'p', ret=n % 2, tag=1)
    c.replace(_a('kill_burst'), 'fippi', ret=0, tag=2, mem=[(1, 3, 0, 4), (2, 3, 0, 4)])
    c.replace(_a('snd_shot_play'), 'pi', ret=0, tag=3, mem=[(0, 3, 0, 4)])
    f = t.rng.uniform
    w = bytearray(t.rng.getrandbits(8) for _ in range(0x18 + 0x7C))
    w[0] = (0, 1, 1)[n % 3]
    y = 0.0 if n % 5 == 4 else (-1, 1)[(n // 3) % 2] * f(0.5, 30)    # exactly 0 now and then: the edge
    struct.pack_into('<3f', w, 4, f(-40, 40), y, f(-3, 3))
    struct.pack_into('<3f', w, 0x10, f(-3, 3), f(-3, 3), f(-3, 3))
    t.ret = 'r0'
    return [t.bytes(bytes(0x18) + bytes(w)) + 0x18]


def shower_make(t):
    """a shower made from its record: part_b_make answers a made work or 0; its speed and place are the record's"""
    made = _made(t, 0) if t.u32(0, 1) else 0
    _calls(t, made)
    t.pokef(FRAME_TIME, t.rng.uniform(0.05, 0.5))
    return [t.bytes(bytes(_record(t, 0x3C)))]


def shower_grid_make(t):
    """the grid of 18 showers from a record, with the stage setting 0 or 1 or 2 (the team bytes by row and column or by
    the sum); part_b_make answers a made work or 0 for each shower"""
    made = _made(t, 0) if t.u32(0, 1) else 0
    _calls(t, made)
    t.poke8(SETTING, (0, 0, 1, 2)[_next() % 4])
    t.pokef(FRAME_TIME, t.rng.uniform(0.05, 0.5))
    return [t.bytes(bytes(_record(t, 0x40)))]
