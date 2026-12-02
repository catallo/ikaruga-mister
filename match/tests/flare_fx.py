"""tests for match/src/flare_fx.c (tools/difftest.py; match/GUIDE.md says how they are written)"""
import struct

from common import ARENA
from model import _Calls

SHIPS = 0x8C1E7E88
G_MODE_PREV, G_FRAME_RUN = 0x8C174E24, 0x8C174E04
CALC_SCREEN = 0x8C07977C

SIGS = {
    'task_create': 'ppii>p', 'task_end': 'p', 'snd_midi_play': 'pi>i', 'njPushMatrixEx': '', 'njPopMatrixEx': '',
    'njSetMatrix': 'pp', 'njTranslateEx': 'p', 'njTranslate': 'pfff', 'njGetMatrix': 'p', 'njRotateX': 'pi',
    'njRotateY': 'pi', 'sprite_draw_here_z': 'fiib8i', 'sprite_draw_here_nearer': 'fiib8i',
    'sprite_draw_3d': 'iib8i>i', 'spin_create_for': 'ifffpppii', 'calc_screen': 'pp>i',
}


def _flare(t, state=None, frames=None):
    """a flare's work (0x9C bytes) with its task header (0x18) before it: its fields made from random values"""
    k = t.u32(0, 4)
    owner = t.bytes(bytes((0, 1 if k == 0 else 0)) + bytes(0x16 + 0x10)) + 0x18
    b = bytearray(0x9C)
    f = t.rng.uniform
    struct.pack_into('<II', b, 0, owner, t.buf(0x40))
    struct.pack_into('<3f', b, 8, f(-3, 3), f(-3, 3), f(-3, 3))
    struct.pack_into('<2f', b, 0x14, t.rng.choice((0.75, 0.3, 0.101, 0.1, 0.0, 0.5)),
                     t.rng.choice((0.05, 0.1, 0.75, 0.0)))
    struct.pack_into('<I', b, 0x1C, t.rng.getrandbits(20))
    b[0x20] = t.u32(0, 255)
    b[0x21] = t.u32(0, 255)
    struct.pack_into('<HH', b, 0x22, frames if frames is not None else
                     t.rng.choice((0, 59, 60, 61, 100, 120, 121, 149, 150, 151, 159, 160, 180, 181, 199, 200, 300)),
                     t.rng.choice((0, 5, 100, 400)))
    b[0x26] = state if state is not None else t.u32(0, 6)
    b[0x27] = t.u32(0, 1)
    b[0x28] = t.rng.choice((0x7F, 5, 4, 3, 0, 200))
    b[0x29] = t.rng.choice((0, 0, 3, 255, 100))
    b[0x2A] = t.rng.choice((0, 0, 3, 250, 251, 252, 253, 254, 255, 100))
    struct.pack_into('<4f', b, 0x2C, t.rng.choice((0.0, 0.0005, 1.0, 0.3, -0.5, 0.0011, 0.9)), f(0.3, 1.2), f(0.2, 1.0),
                     t.rng.choice((0.0, 0.0075, 0.007, 0.002)))
    struct.pack_into('<16f', b, 0x3C, *(f(-1, 1) for _ in range(16)))
    struct.pack_into('<6f', b, 0x7C, t.rng.choice((0.0, 2.5, 2.49, 1.0, 5.0, 4.9)), t.rng.choice((0.025, 0.03, 0.0)),
                     t.rng.choice((0.0, 5.0, 4.9, 1.0)), t.rng.choice((0.025, 0.0, 0.01)),
                     t.rng.choice((0.0, 0.015, 0.0149, 0.01)), t.rng.choice((0.0, 0.03, 0.0299, 0.01)))
    struct.pack_into('<i', b, 0x94, t.rng.randint(-0x8000, 0x8000))
    struct.pack_into('<f', b, 0x98, t.rng.choice((0.0, 0.01, 0.2, 0.5, 1.0)))
    return t.bytes(bytes(0x18) + bytes(b)) + 0x18


def _ships(t):
    a = t.buf(0x20)
    b = t.buf(0x20)
    t.poke8(a + 6, t.u32(0, 1))
    t.poke8(b + 6, t.u32(0, 1))
    t.poke32(SHIPS, a)
    t.poke32(SHIPS + 4, b)


# flare_draw is run deep, with its drawing callees replaced by recorders (rand_f and atan2f run as the game's):
# a shallow stub of calc_screen would not write the screen point, and the routine would read stack junk
DRAW_CALLS = [
    (0x8C05A460, '', 0, ()), (0x8C05A2DC, '', 0, ()), (0x8C05AC4C, 'ip', 0, ()), (0x8C05D1F4, 'p', 0, ((0, 3, 0, 4),)),
    (0x8C05D18C, 'ifff', 0, ()), (0x8C05777C, 'p', 0, ()), (0x8C05A9A0, 'ii', 0, ()), (0x8C05AA34, 'ii', 0, ()),
    (0x8C07B2C8, 'fii-i', 0, ((2, 2, 0, 4),)), (0x8C07B244, 'fii-i', 0, ((2, 2, 0, 4),)),
    (0x8C07B0E4, 'ii-i', 0, ((2, 2, 0, 4),)),
]


def flare_draw(t):
    t.ret = None
    _ships(t)
    t.poke8(G_MODE_PREV, t.rng.choice((6, 8, 10, 3, 1, 3, 10)))
    t.poke32(G_FRAME_RUN, t.u32(0, 1000))
    c = _Calls(t)
    for tag, (addr, sig, ret, mem) in enumerate(DRAW_CALLS, 2):
        c.replace(addr, sig, ret, tag, mem)
    x = t.rng.choice((300.0, 320.0, 330.0, 100.0, 700.0, 319.0))
    y = t.rng.choice((100.0, 240.0, 400.0, 0.0))
    c.replace(CALC_SCREEN, '--', 0, 1, put=((1, [struct.unpack('<I', struct.pack('<f', x))[0],
                                                 struct.unpack('<I', struct.pack('<f', y))[0]]),))
    w = _flare(t)
    if t.u32(0, 5) == 0:
        t.mem[w - ARENA + 0x29] = 0
    elif t.u32(0, 1):
        t.mem[w - ARENA + 0x29] = 99
        t.mem[w - ARENA + 0x2A] = t.rng.choice((0, 77, 78, 255))
    return [w]


def flare_update(t):
    t.shallow = True
    t.ret = None
    t.poke8(G_MODE_PREV, t.rng.choice((8, 9, 3)))
    st = t.rng.choice((0, 0, 0, 1, 1, 1, 2, 3, 4, 5, 5, 6, 7))
    w = _flare(t, state=st, frames=t.rng.choice((120, 121, 150, 151, 159, 160, 161, 179, 180, 181, 180, 181, 199, 200, 201, 59, 60, 61,
                                                  300)) if st < 2 else None)
    if st == 5:
        m = struct.unpack_from('<2f', t.mem, w - ARENA + 0x14)
        struct.pack_into('<2f', t.mem, w - ARENA + 0x14, t.rng.choice((0.2, 0.0505, 0.051, 0.9)), m[1])
        struct.pack_into('<f', t.mem, w - ARENA + 0x2C, t.rng.choice((0.0, 0.0011, 0.0009, 0.3)))
    if st == 4:
        struct.pack_into('<HH', t.mem, w - ARENA + 0x22, t.u32(0, 20), t.rng.choice((10, 20)))
    return [w]


def flare_create(t):
    t.poke8(G_MODE_PREV, t.rng.choice((10, 10, 3, 1)))
    owner = t.bytes(bytes(0x40)) + 0x18
    return [t.f(0.0, 1.0), owner, t.buf(0x40), t.rng.getrandbits(32), t.u32(0, 0xFFFF)]


# the switch's range check is `state > 5` then `state >= 0` as well: the state is a byte, so the second never fails
UNREACHED = {'flare_update': 'the switch tests the byte state for >= 0 (cmp/pz) after > 5: never false'}
