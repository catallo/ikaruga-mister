"""tests for match/src/glide_fx.c (tools/difftest.py; match/GUIDE.md says how they are written)"""
import struct

SIGS = {
    'task_create': 'ppii>p', 'task_end': 'p', 'njSin': 'i>f', 'sprite_draw_pos': 'iipi>i',
}


def _work(t, n, fields=()):
    """a task's work with its 0x18-byte header before it: n bytes, the fields (offset, format, values)"""
    hdr = t.bytes(bytes(0x18))
    b = bytearray(n)
    for off, fmt, vals in fields:
        struct.pack_into(fmt, b, off, *vals)
    t.bytes(bytes(b))
    return hdr + 0x18


def _holder(t):
    return t.bytes(bytes([t.rng.choice((0x00, 0x50, 0xFB, 0xFC, 0xFD, 0xFF, t.u32(0, 255)))]) + bytes(3))


def glide_create(t):
    return [_holder(t), t.floats(5, -100.0, 400.0)]


def glide_update(t):
    h = _holder(t)
    counter = t.rng.choice((0x0, 0x1E00, 0x3FFF, 0x4000, 0x4200, 0x2000, 0x3E00, 0x1000))
    w = _work(t, 0x48, fields=[
        (0, '<B', (t.rng.choice((0, 0x10, 0x78, 0x77, 0x76, 0x70, 0x20, 0x50)),)),
        (4, '<I', (h,)),
        (0x1C, '<ffff', (t.rng.uniform(-200, 600), t.rng.uniform(-200, 600),
                         t.rng.uniform(-200, 600), t.rng.uniform(0, 2))),
        (0x30, '<ff', (320.0, 240.0)),
        (0x40, '<f', (t.rng.uniform(0.5, 2.0),)),
        (0x44, '<i', (counter,)),
    ])
    return [w]


def glide_draw(t):
    t.shallow = True
    w = _work(t, 0x48, fields=[(0, '<B', (t.u32(0, 255),)), (8, '<ff', (t.rng.uniform(0, 640), t.rng.uniform(0, 480)))])
    return [w]
