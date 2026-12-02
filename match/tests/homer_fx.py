"""tests for match/src/homer_fx.c (tools/difftest.py; match/GUIDE.md says how they are written)"""
import struct

from model import _Calls

SHIPS, CAM = 0x8C1E7E88, 0x8C1E7E90
STAGE_FLAGS, RAND_SEED = 0x8C1E7D50, 0x8C174E90
POLAR_POINT, DEBRIS_BURST, ABSORB_PUFF = 0x8C0796E0, 0x8C09093C, 0x8C090BD8
HIT_LIST_ADD = 0x8C08A5E4
NJ_PUSH, NJ_POP, NJ_UNIT, NJ_ROTATE_Z, NJ_CALC_POINT = 0x8C05A460, 0x8C05A2DC, 0x8C05D20C, 0x8C05AAD0, 0x8C03C5E4

SIGS = {
    'task_create': 'ppii>p', 'task_end': 'p', 'rand16': '>i', 'njPushMatrixEx': '', 'njPopMatrixEx': '',
    'njTranslate': 'pfff', 'njRotateZ': 'pi', 'njScale': 'pfff', 'sprite_draw_here_z': 'fiib8i', 'hit_list_add': 'ib64',
}


def _ships(t):
    for i in range(2):
        t.poke32(SHIPS + 4 * i, t.bytes(struct.pack('<32f', *[t.rng.uniform(-30, 30) for _ in range(32)])))


def _task(t, dying=0):
    """a bare task (its header's dying byte at +1, then 8 bytes of work): returns the work's address"""
    hdr = bytearray(0x18)
    hdr[1] = dying
    addr = t.bytes(bytes(hdr))
    t.bytes(bytes(0xAC))
    return addr + 0x18


_calls = [0]
SPARK_FLASH = (0, 3, 0, 4, 2, 0, 5, 1, 0, 3, 2, 0)      # the spark scenes (every other call): its count; 0 is a start
SPARK_HIT = (1, 0, 1, 0, 0, 1, 0, 0, 0, 0, 0, 0)


def _work(t, draw=False, spark=False):
    _calls[0] += 1
    n = _calls[0]
    b = bytearray(0xAC)

    def put(off, fmt, *vals):
        struct.pack_into(fmt, b, off, *vals)

    mode = n % 8
    m = t.rng.choice((0.0, 0.0, 1.5, 10.0))
    x, y = t.rng.uniform(-29, 29), t.rng.uniform(-39, 39)
    if mode == 0:
        x = t.rng.choice((-30.0 - m, 30.0 + m, -31.0 - m, 35.0 + m))
    if mode == 1:
        y = t.rng.choice((-40.0 - m, 40.0 + m, -41.0 - m, 45.0 + m))
    if not draw and n % 11 == 3:
        x = -30.0 - m - 0.01 if t.u32(0, 1) else 30.0 + m + 0.01
    put(0, '<3f', x, y, 0.0)
    put(0xC, '<f', t.rng.choice((1.0003, 1.001, 1.0004)))
    put(0x10, '<3f', t.rng.uniform(-2, 2), t.rng.uniform(-2, 2), t.rng.uniform(-1, 1))
    put(0x1C, '<f', m)
    put(0x22, 'B', t.u32(0, 3))
    put(0x23, 'B', t.rng.choice((0, 0, 0, 0, 0, 1, 8, 9)))
    put(0x28, '<H', (1, 1, 1, 0, 1, 1, 1, 5)[n % 8] if mode > 1 or draw else 1)
    put(0x60, 'B', (0, 2, 1, 3, 1, 4, 0xFF, 5, 7, 6)[n % 10])
    put(0x61, 'B', (1, 0, 1, 1, 0, 1, 1)[n % 7])
    put(0x62, 'B', t.rng.choice((1, 3)))
    put(0x63, 'B', t.rng.choice((7, 15)))
    put(0x64, '<i', t.rng.randint(-0x20000, 0x20000))
    put(0x68, '<I', 0x11000)
    put(0x6C, '<I', 0x11000 + t.u32(0, 15))
    put(0x70, '<I', t.rng.getrandbits(32))
    put(0x74, '<f', t.rng.uniform(0.3, 2.0))
    put(0x78, '<2f', t.rng.uniform(0.3, 2.0), t.rng.uniform(0.3, 2.0))
    put(0x80, 'B', (0, 0, 4, 3, 2, 1, 5, 0, 0, 2, 0)[n % 11])
    put(0x81, 'B', t.u32(0, 255))
    put(0x84, '<I', t.rng.getrandbits(32))
    put(0x88, '<3f', t.rng.uniform(-30, 30), t.rng.uniform(-40, 40), t.rng.uniform(-2, 2))
    put(0x94, '<2f', t.rng.uniform(0.2, 2.0), t.rng.uniform(0.2, 2.0))
    put(0x9C, '<i', t.rng.randint(-0x8000, 0x8000))
    owner = t.rng.choice((0, 0, 0, 1, 2))
    sc = None if (spark or draw or n % 2 == 0) else (n // 2) % 12
    links = [t.rng.choice((0, 1, 2)), t.rng.choice((0, 1, 2))]
    if sc is not None:
        put(0x23, 'B', 0)
        put(0x28, '<H', 1)
        owner = 0
        links = [0, 0]
        put(0, '<2f', 1.0, 2.0)
        put(0x61, 'B', 1)
        put(0x60, 'B', 1)
        if sc == 0:
            put(0, '<2f', 30.0 + m + 0.5, 2.0)
        elif sc == 1:
            put(0x28, '<H', 0)
        elif sc == 2:
            put(0x28, '<H', 0)
            put(0x23, 'B', 8)
        elif sc == 3:
            owner = 2
        elif sc == 4:
            put(0x23, 'B', t.rng.choice((1, 8, 0x80)))
        elif sc == 6:
            links = [2, 2]
        elif sc == 7:
            links = [1, 1]
        elif sc == 8:
            put(4, '<f', -40.0 - m - 0.5)
        elif sc == 9:
            put(0x61, 'B', 0)
        elif sc == 10:
            put(0x60, 'B', 0xFF)
        elif sc == 11:
            links = [2, 1]
    if spark:                    # in the field, whole, an even age: the first random number decides the spark
        put(0, '<2f', 1.0, 2.0)
        put(0x23, 'B', 0)
        put(0x28, '<H', 1)
        put(0x60, 'B', 2)
        put(0x61, 'B', 1)
        put(0x80, 'B', SPARK_FLASH[(n // 2) % 12])
        owner = 0
    put(0xA0, '<I', 0 if owner == 0 else _task(t, dying=owner - 1))
    for k, off in enumerate((0xA4, 0xA8)):
        c = 0 if spark else links[k]
        if c == 1:
            put(off, '<I', _task(t, dying=0))
        elif c == 2:
            put(off, '<I', _task(t, dying=1))
    addr = t.bytes(bytes(0x18))
    t.bytes(bytes(b))
    return addr + 0x18


def _matrix(t, c):
    c.replace(NJ_PUSH, '', 0, 4)
    c.replace(NJ_POP, '', 0, 5)
    c.replace(NJ_UNIT, 'i', 0, 6)
    c.replace(NJ_ROTATE_Z, 'ii', 0, 7)


def _seed_hit(rng):
    """a seed whose first rand16 has its low 5 bits clear (rand16: s = ((4s+2)(4s+3)) >> 2, the low 16 bits returned)"""
    while True:
        s = rng.getrandbits(32)
        n = (((s * 4 + 2) * (s * 4 + 3)) & 0xFFFFFFFF) >> 2
        if n & 0x1F == 0:
            return s


def homer_update(t):
    t.poke32(RAND_SEED, _seed_hit(t.rng) if (_calls[0] + 1) % 2 == 0 and SPARK_HIT[((_calls[0] + 1) // 2) % 12] else t.rng.getrandbits(32))
    _ships(t)
    t.poke8(STAGE_FLAGS, 2 if (_calls[0] + 1) % 2 == 1 and ((_calls[0] + 1) // 2) % 12 == 5 else 0)
    c = _Calls(t)
    c.cell = t.words([t.buf(0x1000)])
    c.replace(POLAR_POINT, 'fi-', 0, 1, put=((1, [t.rng.getrandbits(32) & 0x3FFFFFFF | 0x3E000000, 0x3F000000, 0x3E800000]),))
    _matrix(t, c)
    c.replace(NJ_CALC_POINT, 'pp', 0, 8, mem=((0, 3, 0, 4),),
              put=((1, [t.rng.getrandbits(32) & 0x3FFFFFFF | 0x3E000000, 0x3F000000, 0x3E800000]),))
    c.replace(DEBRIS_BURST, 'p', 0, 2, mem=((0, 3, 0, 4),))
    c.replace(ABSORB_PUFF, 'pi', 0, 3, mem=((0, 3, 0, 4),))
    t.ret = None
    return [_work(t, spark=(_calls[0] + 1) % 2 == 0)]


def homer_draw(t):
    cam = t.bytes(bytes(0x20))
    t.poke32(cam + 8, t.rng.randint(-500, 500) & 0xFFFFFFFF)
    t.poke32(CAM, cam)
    t.shallow = True
    t.ret = None
    return [_work(t, draw=True)]
