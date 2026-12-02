"""tests for match/src/s1_dusk.c (tools/difftest.py; match/GUIDE.md says how they are written)"""
import struct

STAGE_POS, STAGE_FLAG_35, FRAME_RUN, FOG_RGB = 0x8C1E7D64, 0x8C1E7D59, 0x8C174E04, 0x8C1E7E2C

UNREACHED = {'dusk_update': "the switch's compare against 0 (8C09EAA0): the state byte is read unsigned, so it is never below 0"}


def _work(t, size, fields=None):
    """a task's work of size bytes (junk), the 0x18-byte header before it; fields: {offset: (format, value)}"""
    body = bytearray(t.rng.randrange(256) for _ in range(size))
    for off, (fmt, v) in (fields or {}).items():
        struct.pack_into(fmt, body, off, v)
    return t.bytes(bytes(0x18) + bytes(body)) + 0x18


def _fog(t):
    """the fog as the stage left it: its colour and range (stage_state_q +0x108), which dusk_fog resets"""
    t.poke32(FOG_RGB, t.rng.getrandbits(32) | 0x01010101)
    t.pokef(FOG_RGB + 4, t.rng.uniform(-300, 0))
    t.pokef(FOG_RGB + 8, t.rng.uniform(-300, 0))


def dusk_fog(t):
    t.ret = None
    _fog(t)
    return []


def dusk_start(t):
    t.ret = None
    _fog(t)
    return []


def dusk_update(t):
    t.ret = None
    _fog(t)
    rng = t.rng
    state = rng.choice((0, 0, 1, 1, 1, 2, 2, 2, 3, 3, 3, 4, 4, 4, 4, 5, 200, 255))
    t.pokef(STAGE_POS, rng.choice((7499.0, 7500.0, 7500.5, 100.0, 9000.0)))
    t.poke8(STAGE_FLAG_35, rng.choice((0, 0, 1, 0xFF)))
    t.poke32(FRAME_RUN, rng.randint(0, 1000) & ~1 if state == 4 and rng.random() < 0.6 else rng.randint(0, 1000))
    speed = rng.choice((0.0, 3.95, 3.99, 4.0, 4.5, 1.9, 2.0, 2.005, 2.5, rng.uniform(0, 6)))
    scroll = rng.choice((0.0, 199.0, 199.95, 200.0, 201.0, rng.uniform(0, 210)))
    w = _work(t, 0x14, {0: ('<B', state), 4: ('<i', rng.randint(-0x8000, 0x8000)),
                          8: ('<i', rng.choice((0, 0x36, 0x37, 0x37, 0x37, 0x38, 0x39, rng.randint(-5, 70)))),
                          0xC: ('<f', scroll), 0x10: ('<f', speed)})
    return [w]


def dusk_create(t):
    t.ret = None
    return []


def dusk_banner_init(t):
    t.ret = None
    return [_work(t, 0x2C)]


def dusk_banner_update(t):
    t.ret = None
    return [_work(t, 0x2C, {2: ('<H', t.rng.choice((0, 598, 599, 600, 601, 0xFFFF, t.rng.randint(0, 700))))})]


def dusk_banner_create(t):
    t.ret = None
    return []


def dusk_begin(t):
    t.ret = None
    _fog(t)
    return []
