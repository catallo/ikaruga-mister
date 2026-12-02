"""tests for match/src/drop_part.c (tools/difftest.py; match/GUIDE.md says how they are written). part_c_make is a
recorder (it notes the record's words and answers a made work, or 0); area_probe, kill_burst and snd_shot_play are
recorders too (the area is the game's: its answer is chosen here; the burst and the sound are not run)."""
import struct

from model import _Calls

PART_C_MAKE = 0x8C094414
AREA_PROBE = 0x8C08B1E4
KILL_BURST = 0x8C090394
SND_SHOT_PLAY = 0x8C07E1B0


def _made(t):
    """a made family C work: its header (0x18) and 0x78 bytes of junk, its extra pointer (+0x74) at 12 bytes"""
    w = bytearray(t.rng.getrandbits(8) for _ in range(0x18 + 0x78))
    struct.pack_into('<I', w, 0x18 + 0x74, t.buf(12))
    return t.bytes(bytes(w)) + 0x18


def drop_make(t):
    c = _Calls(t)
    rng = t.rng
    made = _made(t) if t.u32(0, 1) else 0
    c.replace(PART_C_MAKE, 'pi', ret=made, tag=1, mem=[(0, 6, 0, 4)])
    src = t.bytes(bytes(rng.getrandbits(8) for _ in range(0x3C)))
    t.ret = 'r0'
    return [src, t.f(-3, 0), t.f(-3, 0.5), rng.choice((0, 1, 5, 30, -1, 0x7FFF, rng.randrange(40)))]


def drop_fall(t):
    c = _Calls(t)
    rng = t.rng
    made = _made(t) if t.u32(0, 1) else 0
    c.replace(PART_C_MAKE, 'pi', ret=made, tag=1, mem=[(0, 6, 0, 4)])
    src = t.bytes(bytes(rng.getrandbits(8) for _ in range(0x3C)))
    t.ret = 'r0'
    return [src]


def drop_step(t):
    c = _Calls(t)
    rng = t.rng
    f = rng.uniform
    w = bytearray(rng.getrandbits(8) for _ in range(0x78))
    x = t.bytes(struct.pack('<HHff', rng.choice((0, 5, 19, 20, 21, 22, 30)), rng.choice((0, 3, 10, 19, 20, 21, 40)),
                            f(-1.5, -0.5), f(-0.1, 0.0)))
    state = rng.choice((0, 0, 1, 2, 3))
    w[0x68] = state
    w[0] = t.u32(0, 1)
    struct.pack_into('<I', w, 0x74, x)
    struct.pack_into('<3f', w, 4, f(-30, 30), f(-30, 30), f(-5, 5))
    struct.pack_into('<3f', w, 0x10, rng.choice((0.0, f(-1, 1))), f(-2, 2), f(-1, 1))
    # the area takes the drop on half the calls: its answer is the test's choice
    c.replace(AREA_PROBE, 'p', ret=rng.choice((0, 1)))
    c.replace(KILL_BURST, 'fippi', 0)
    c.replace(SND_SHOT_PLAY, 'pi', 0)
    t.ret = 'r0'
    return [t.bytes(bytes(w))]
