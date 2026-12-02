"""tests for match/src/absorb.c (tools/difftest.py; match/GUIDE.md says how they are written)"""
import struct

SHIPS, CAM = 0x8C1E7E88, 0x8C1E7E90
SIGS = {
    'task_create': 'ppii>p', 'task_end': 'p', 'rand16': '>i', 'power_add': 'ii',
    'njPushMatrixEx': '', 'njPopMatrixEx': '', 'njTranslate': 'pfff', 'sprite_draw_here': 'iipi', 'sprite_draw_here_z': 'fiipi',
}


def _ships(t):
    """the two ships (0x80 bytes each, the floats at 0x60 to 0x68 as places), and the ships' table"""
    for i in range(2):
        t.poke32(SHIPS + 4 * i, t.bytes(struct.pack('<32f', *[t.rng.uniform(-30, 30) for _ in range(32)])))


def _src(t):
    b = bytearray(0x24)
    struct.pack_into('<3f', b, 0, t.rng.uniform(-30, 30), t.rng.uniform(-40, 40), t.rng.uniform(-2, 2))
    struct.pack_into('<3f', b, 0x10, t.rng.uniform(-2, 2), t.rng.uniform(-2, 2), t.rng.uniform(-2, 2))
    b[0x22] = t.u32(0, 255)
    b[0x23] = t.u32(0, 255)
    return t.bytes(bytes(b))


def _cam(t):
    cam = t.bytes(bytes(0x20))
    t.poke32(cam + 8, t.rng.randint(-500, 500) & 0xFFFFFFFF)
    t.poke32(CAM, cam)


def absorb_puff_create(t):
    _ships(t)
    if t.u32(0, 3) == 0:
        t.shallow = True
    return [_src(t), t.u32(0, 255)]


def absorb_puff_one(t):
    _ships(t)
    return [_src(t)]


def _work(t, alpha, dying=0, fields=()):
    """a puff's work (0x3C bytes) with its task header before it"""
    hdr = bytearray(0x18)
    hdr[1] = dying
    addr = t.bytes(bytes(hdr))
    b = bytearray(0x3C)
    b[1] = alpha
    for off, fmt, vals in fields:
        struct.pack_into(fmt, b, off, *vals)
    t.bytes(bytes(b))
    return addr + 0x18


def _puff_fields(t):
    f = [(0x04, '<3f', (t.rng.uniform(-30, 30), t.rng.uniform(-40, 40), t.rng.uniform(-2, 2))),
         (0x10, '<3f', (t.rng.uniform(-2, 2), t.rng.uniform(-2, 2), t.rng.uniform(-2, 2))),
         (0x1C, '<f', (t.rng.uniform(0.0, 0.125),)),
         (0x20, '<f', (t.rng.uniform(0.1, 1.5),)),
         (0x34, '<f', (t.rng.choice((0.0, 100.0, 5.0, t.rng.uniform(0.0, 100.0))),)),
         (0x38, '<f', (t.rng.uniform(0.0, 2.0),)),
         (0x00, 'B', (t.u32(0, 1),)),
         ]
    return f


def absorb_puff_update(t):
    _ships(t)
    alpha = t.rng.choice((0xFF, 0x30, 0x20, 0x18, 0x10, 0x08))
    f = _puff_fields(t)
    return [_work(t, alpha, dying=0, fields=f)]


def absorb_puff_draw(t):
    t.shallow = True
    _ships(t)
    _cam(t)
    f = _puff_fields(t)
    f = [x for x in f if x[0] != 0x00]
    f.append((0x00, 'B', (t.u32(0, 1),)))
    t.ret = None
    return [_work(t, t.u32(0, 255), dying=0, fields=f)]
