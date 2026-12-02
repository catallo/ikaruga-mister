"""tests for match/src/shot_spark.c (tools/difftest.py; match/GUIDE.md says how they are written). The part maker
(part_b_make), the burst (kill_burst), the sound, the area probe and task_end are replaced by recorders (model.py's
_Calls) that note their arguments and give back what the test chooses."""
import struct

from model import _Calls

TASK_END = 0x8C079474
PART_B_MAKE = 0x8C09419C            # part_b_make
KILL_BURST = 0x8C090394             # kill_burst
SND_SHOT_PLAY = 0x8C07E1B0          # snd_shot_play
AREA_PROBE = 0x8C08B1E4             # area_probe
# the part's init struct: x, y, z and the zeros (0x0 to 0x14), and the flag at 0x38
INIT = [(0, 6, 0, 4), (0, 1, 0x38, 1, 'b')]      # six words, then the flag byte alone (its neighbours are leftovers)


def _blob(t, n, fields=()):
    """n bytes of junk (the same in both runs) with fields (offset, format, values) set; returns its address"""
    b = bytearray(t.rng.getrandbits(8) for _ in range(n))
    for off, fmt, vals in fields:
        struct.pack_into(fmt, b, off, *vals)
    return t.bytes(bytes(b))


def _part_room(t):
    """part_b_make's answer: a part's work (0x90 bytes of junk) or 0 when there is no room"""
    return _blob(t, 0x90) if t.u32(0, 3) else 0


def edge_spark_step(t):
    rng = t.rng
    count = rng.choice((0, 1, 100, 153, 154, 154, 155, rng.randrange(0x10000)))
    extra = _blob(t, 8, [(0, '<H', (count,))])
    state = rng.choice((0, 0, 1, 2, 3, 4, 255))
    vx = rng.choice((0.0, 0.5, -0.5, 2.0, -2.0, rng.uniform(-1, 1)))
    x = rng.choice((-30.0, -11.5, -11.4, -12.0, 11.4, 11.5, 12.0, 30.0, rng.uniform(-20, 20)))
    w = _blob(t, 0x80, [(0, '<B', (rng.getrandbits(8),)), (4, '<2f', (x, rng.uniform(-30, 30))),
                        (0x10, '<2f', (vx, rng.uniform(-1, 1))), (0x68, '<B', (state,)),
                        (0x78, '<I', (extra,))])
    t.ret = 'r0'
    return [w]


def edge_spark_make(t):
    c = _Calls(t)
    x = t.rng.choice((-50.0, -35.0, 0.0, 35.0, 50.0, t.rng.uniform(-60, 60)))
    y = t.rng.uniform(-30, 30)
    c.replace(PART_B_MAKE, '-i', _part_room(t), mem=INIT)
    return [t.f(x, x), t.f(y, y), t.rng.getrandbits(8)]


def _piece(t):
    """a piece: its task header (0x18 bytes, its dying byte set or not) then 0x40 bytes of work (x, y at +4, +8)"""
    rng = t.rng
    head = bytearray(0x18)
    head[1] = rng.choice((0, 1, 1, 5))
    x = rng.choice((-20.0, 0.0, 20.0, rng.uniform(-40, 40)))
    y = rng.choice((-25.0, -20.0, -19.0, -40.0, rng.uniform(-30, 10)))
    body = bytearray(rng.getrandbits(8) for _ in range(0x40))
    struct.pack_into('<2f', body, 4, x, y)
    return t.bytes(bytes(head) + bytes(body)) + 0x18


def shot_edge_update(t):
    c = _Calls(t)
    piece = _piece(t)
    c.replace(PART_B_MAKE, '-i', _part_room(t), mem=INIT)
    c.replace(TASK_END, 'p', 0)
    return [t.words([piece])]


def bounce_part_step(t):
    c = _Calls(t)
    rng = t.rng
    state = rng.choice((0, 0, 1, 1, 2))
    x = rng.choice((-30.0, -22.5, -22.4, 22.4, 22.5, 30.0, rng.uniform(-30, 30)))
    vx = rng.choice((0.0, 1.0, -1.0, 3.0, -3.0, rng.uniform(-3, 3)))
    w = _blob(t, 0x80, [(0, '<B', (rng.getrandbits(8),)), (4, '<2f', (x, rng.uniform(-30, 30))),
                        (0x10, '<2f', (vx, rng.uniform(-2, 2))), (0x68, '<B', (state,))])
    c.replace(AREA_PROBE, 'p', t.u32(0, 1))
    c.replace(KILL_BURST, 'fippi', 0)
    c.replace(SND_SHOT_PLAY, 'pi', 0)
    t.ret = 'r0'
    return [w]
