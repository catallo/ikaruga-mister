"""tests for match/src/wipe_fx.c (tools/difftest.py; match/GUIDE.md says how they are written)"""
import struct

SIGS = {
    'task_create': 'ppii>p', 'task_end': 'p', 'njDrawPolygon2DExStart': 'i', 'njDrawPolygon2DExSetData': 'pi',
    'njDrawPolygon2DExEnd': '',
    'draw_blend': 'i', 'sprite_draw_pos': 'iipi>i',
}


def _work(t, n, dying=0, fields=()):
    """a task's work with its 0x18-byte header before it: n bytes, the fields (offset, format, values)"""
    hdr = bytearray(0x18)
    hdr[1] = dying
    addr = t.bytes(bytes(hdr))
    b = bytearray(n)
    for off, fmt, vals in fields:
        struct.pack_into(fmt, b, off, *vals)
    t.bytes(bytes(b))
    return addr + 0x18


def _holder(t):
    """an object with a flag at +2 and a place at +0x50"""
    b = bytearray(0x80)
    b[2] = t.u32(0, 1)
    struct.pack_into('<5f', b, 0x50, t.rng.uniform(0, 640), t.rng.uniform(0, 480), 1.0, 1.0, 1.0)
    return t.bytes(bytes(b))


def wipe_mark_create(t):
    return [_holder(t), t.u32(0, 0xFFFF)]


def wipe_mark_update(t):
    h = _holder(t)
    m = _work(t, 0xC, fields=[(0, '<I', (h,)), (4, '<BB', (t.rng.choice((0, 1, 2, 3)), t.rng.choice((0, 3, 6, 100, 200, 255, 199, 4, 5))))])
    return [m]


def wipe_mark_draw(t):
    t.shallow = True
    h = _holder(t)
    m = _work(t, 0xC, fields=[(0, '<I', (h,)), (4, '<BB', (t.rng.choice((0, 1)), t.rng.choice((0, 77, 255))))])
    return [m]


def wipe_draw(t):
    t.shallow = True
    w = _work(t, 0x5C, fields=[(0, '<BBB', (0, 0, 0))])
    return [w]


def wipe_update(t):
    w = _work(t, 0x5C, fields=[
        (0, '<BB', (t.rng.choice((0, 1, 2, 2, 0, 3)), t.rng.choice((0, 3, 6, 100, 200, 255, 199, 4, 5)))),
        (4, '<H', (t.rng.choice((0x1F, 0x20, 0x28, 0x30, 0x38, 0x10, 0x39)),)),
        (6, '<H', (t.rng.choice((0, 0xB4, 0xB5, 0xB6, 3)),)),
        (8, '<I', (t.u32(0, 1000),)),
        (0xC, '<f', (t.rng.uniform(0, 300),)),
    ])
    return [w]


def wipe_create(t):
    return [t.u32(0, 0xFFFF)]
