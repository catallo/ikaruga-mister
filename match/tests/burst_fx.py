"""tests for match/src/burst_fx.c (tools/difftest.py; match/GUIDE.md says how they are written)"""
import struct


CAM = 0x8C1E7E90

SIGS = {
    'task_create': 'ppii>p', 'task_end': 'p', 'njPushMatrixEx': '', 'njPopMatrixEx': '', 'njTranslate': 'pfff',
    'sprite_draw_here_nearer': 'fiipi',
}


def _work(t, n, fields=()):
    """a task's work: its 0x18-byte header before it, then n bytes with the fields (offset, format, values)"""
    addr = t.bytes(bytes(0x18))
    b = bytearray(n)
    for off, fmt, vals in fields:
        struct.pack_into(fmt, b, off, *vals)
    t.bytes(bytes(b))
    return addr + 0x18


def _pos(t):
    return t.bytes(struct.pack('<3f', t.rng.uniform(-30, 30), t.rng.uniform(-40, 40), t.rng.uniform(-2, 2)))


def _alpha(t):
    return t.rng.choice((0xFF, 21, 20, 28, 9, 8, 0, 60, 200, t.u32(0, 255)))


def halo_update(t):
    w = _work(t, 0x1C, fields=[
        (0, '<B', (_alpha(t),)),
        (0x14, '<2f', (t.rng.uniform(-1, 3), t.rng.uniform(-1, 3))),
    ])
    return [w]


def halo_draw(t):
    cam = t.bytes(bytes(0x20))
    t.poke32(cam + 8, t.rng.randint(-500, 500) & 0xFFFFFFFF)     # the camera's dist
    t.poke32(CAM, cam)
    t.shallow = True
    t.ret = None
    w = _work(t, 0x1C, fields=[
        (0, '<B', (_alpha(t),)),
        (4, '<I', (t.rng.getrandbits(32),)),
        (8, '<3f', (t.rng.uniform(-30, 30), t.rng.uniform(-40, 40), t.rng.uniform(-2, 2))),
        (0x14, '<2f', (t.rng.uniform(0.1, 2.0), t.rng.uniform(0.1, 2.0))),
    ])
    return [w]


def halo_create(t):
    t.ret = None
    return [t.u32(0, 1), _pos(t)]


def puff_update(t):
    w = _work(t, 0x20, fields=[(0, '<B', (_alpha(t),))])
    return [w]


def puff_draw(t):
    cam = t.bytes(bytes(0x20))
    t.poke32(cam + 8, t.rng.randint(-500, 500) & 0xFFFFFFFF)     # the camera's dist
    t.poke32(CAM, cam)
    t.shallow = True
    t.ret = None
    w = _work(t, 0x20, fields=[
        (0, '<B', (_alpha(t),)),
        (4, '<I', (t.rng.getrandbits(32),)),
        (8, '<I', (t.rng.getrandbits(32),)),
        (0xC, '<3f', (t.rng.uniform(-30, 30), t.rng.uniform(-40, 40), t.rng.uniform(-2, 2))),
        (0x18, '<2f', (t.rng.uniform(0.1, 2.0), t.rng.uniform(0.1, 2.0))),
    ])
    return [w]


def puff_create(t):
    t.ret = None
    return [t.u32(0, 1), t.rng.choice((0xFF, 0x20, 0x08, 0x40, t.u32(0, 255))), _pos(t)]
