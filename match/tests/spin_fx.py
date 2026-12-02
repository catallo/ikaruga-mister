"""tests for match/src/spin_fx.c (tools/difftest.py; match/GUIDE.md says how they are written)"""
import struct

SHIPS = 0x8C1E7E88

SIGS = {
    'task_end': 'p', 'njPushMatrixEx': '', 'njPopMatrixEx': '', 'njSetMatrix': 'pp', 'njRotateX': 'pi',
    'njRotateY': 'pi', 'njRotateZ': 'pi', 'njScale': 'pfff', 'njTranslate': 'pfff', 'translation_rot': 'p',
}


def spin_update(t):
    """a spin made from random values (the snapshots have none alive): its owner ended, its stop byte set, its
    life run out or not, its alpha below and at 200, its flags with bit 0 clear and set"""
    t.ret = None
    t.shallow = True
    k = t.u32(0, 5)
    owner = t.bytes(bytes((0, 1 if k == 0 else 0)) + bytes(0x16 + 0x10)) + 0x18   # the owner has ended (k 0)
    stop = 0
    if k == 1 or t.u32(0, 3) == 0:                      # a stop byte, set or clear
        stop = t.bytes(bytes((1 if k == 1 else t.rng.choice((0, 0, 7)), 0, 0, 0)))
    b = bytearray(0x40)
    b[0] = t.rng.choice((0, 100, 196, 197, 200, 255))
    b[1] = t.rng.getrandbits(8)
    struct.pack_into('<Iiiii', b, 4, stop, *(t.rng.randint(-0x8000, 0x7FFF) for _ in range(4)))
    struct.pack_into('<I', b, 0x18, owner)
    life = 0.0 if k == 3 else t.rng.choice((1.0, 0.5, -0.3, 0.02))
    struct.pack_into('<3f', b, 0x1C, t.rng.uniform(-3, 3), life, t.rng.choice((-0.02, -0.05, 0.01)))
    struct.pack_into('<I', b, 0x3C, t.buf(0x40))
    return [t.bytes(bytes(0x18) + bytes(b)) + 0x18]


def spin_create(t):
    owner = t.bytes(bytes(0x40)) + 0x18
    stop = t.buf(4) if t.u32(0, 1) else 0
    mat = t.buf(0x40)
    return [t.u32(0, 7), t.f(-2.0, 2.0), t.f(0.0, 0.05), t.f(0.0, 4.0), owner, stop, mat,
            t.rng.randint(-0x8000, 0x7FFF), t.rng.randint(-0x8000, 0x7FFF)]


def spin_create_for(t):
    a = t.buf(0x20)
    b = t.buf(0x20)
    t.poke8(a + 6, t.u32(0, 1))
    t.poke8(b + 6, t.u32(0, 1))
    t.poke32(SHIPS, a)
    t.poke32(SHIPS + 4, b)
    owner = t.bytes(bytes(0x40)) + 0x18
    return [t.u32(0, 1), t.f(-2.0, 2.0), t.f(0.0, 0.05), t.f(0.0, 4.0), owner, t.buf(4), t.buf(0x40),
            t.rng.randint(-0x8000, 0x7FFF), t.rng.randint(-0x8000, 0x7FFF)]
