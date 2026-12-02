"""tests for match/src/ship_fx.c (tools/difftest.py; match/GUIDE.md says how they are written)"""
import struct

from model import _Calls

SHIPS, CAM = 0x8C1E7E88, 0x8C1E7E90
TASK_CREATE, TASK_END = 0x8C079314, 0x8C079474
SPRITE_Z, SPRITE_HERE, SPRITE_NEAR = 0x8C07B2C8, 0x8C07B1C8, 0x8C07B244
NJ_PUSH, NJ_POP, NJ_TRANSLATE, NJ_SIN = 0x8C05A460, 0x8C05A2DC, 0x8C05D18C, 0x8C05B408
SIGS = {
    'task_create': 'ppii>p', 'task_end': 'p', 'njTranslate': 'pfff', 'njSin': 'i>f', 'njPopMatrixEx': '',
    'njPushMatrixEx': '',
    'sprite_draw_here_z': 'fii-i', 'sprite_draw_here': 'ii-i', 'sprite_draw_here_nearer': 'fii-i',
}


def _ship(t, player):
    """a ship's bytes: the status bytes 0 and 1, the flag at 6, +0x18 and its pos at 0x60; returns its address"""
    b = bytearray(t.rng.getrandbits(8) for _ in range(0x70))
    b[0] = t.rng.choice((0, 0, 0, 0x01, 0x20, 0x24, 0x04))
    b[1] = t.rng.choice((0, 0, 0, 0x10, 0x20, 0x04))
    b[6] = t.u32(0, 1)
    struct.pack_into('<H', b, 0x18, t.rng.choice((0, 1, 2, 0x11)))
    struct.pack_into('<3f', b, 0x60, t.rng.uniform(-30.0, 30.0), t.rng.uniform(-40.0, 40.0),
                     t.rng.uniform(-2.0, 2.0))
    return t.bytes(bytes(b))


def _ships(t):
    for p in range(2):
        t.poke32(SHIPS + 4 * p, _ship(t, p))
    cam = t.bytes(bytes(0x20))
    t.poke32(cam + 8, t.rng.randint(-500, 500) & 0xFFFFFFFF)     # StageCam.dist
    t.poke32(CAM, cam)


def _body(t, n, fields):
    """a task's work (0x18 bytes of header before it): the bytes made from fields (offset, format, value)"""
    hdr = t.bytes(bytes(0x18))
    b = bytearray(n)
    for off, fmt, v in fields:
        struct.pack_into(fmt, b, off, *v) if isinstance(v, tuple) else struct.pack_into(fmt, b, off, v)
    t.bytes(bytes(b))
    return hdr + 0x18


def _matrix(c):
    c.replace(NJ_PUSH, '', 0, 4)
    c.replace(NJ_POP, '', 0, 5)
    c.replace(NJ_TRANSLATE, '-fff', 0, 6)
    c.replace(NJ_SIN, 'i', 0, 7)


def _sprites(c):
    c.replace(SPRITE_Z, 'fii-i', 0, 1, mem=[(2, 2, 0, 4)])
    c.replace(SPRITE_HERE, 'ii-i', 0, 2, mem=[(2, 2, 0, 4)])
    c.replace(SPRITE_NEAR, 'fii-i', 0, 3, mem=[(2, 2, 0, 4)])


def glow_create(t):
    _ships(t)
    return [t.u32(0, 1), t.u32(0, 1)]


def glow_update(t):
    _ships(t)
    f = t.rng.uniform
    if t.u32(0, 1):             # the step to 0.3 exactly (the scale minus 0.15 is 0.3 in single precision)
        phase, scale = 1, 0.45000001788139343
    else:
        phase, scale = t.rng.choice((0, 1, 2, 2, 3, 4)), t.rng.choice((1.85, 0.3, 0.4, 2.0, 0.0))
    w = _body(t, 0x20, [
        (0, '<BBBB', (t.u32(0, 1), t.u32(0, 1), phase,
                      t.rng.choice((0xFF, 0x20, 0x1F, 0x08, 0x40, 0x60)))),
        (4, '<H', t.u32(0, 0xFFFF)), (8, '<3f', (f(-30, 30), f(-40, 40), f(-2, 2))),
        (0x14, '<I', t.rng.getrandbits(32)), (0x18, '<I', t.rng.getrandbits(32)),
        (0x1C, '<f', scale),
    ])
    return [w]


def glow_draw(t):
    t.shallow = True
    _ships(t)
    c = _Calls(t)
    _sprites(c)
    f = t.rng.uniform
    w = _body(t, 0x20, [
        (0, '<BBBB', (t.u32(0, 1), t.u32(0, 1), t.u32(0, 2), t.rng.choice((0xFF, 0x20, 0x80)))),
        (8, '<3f', (f(-30, 30), f(-40, 40), f(-2, 2))),
        (0x14, '<I', t.rng.getrandbits(32)), (0x18, '<I', t.rng.getrandbits(32)),
        (0x1C, '<f', t.rng.uniform(0.3, 2.0)),
    ])
    return [w]


def charge_create(t):
    _ships(t)
    return [t.u32(0, 1)]


def charge_update(t):
    _ships(t)
    w = _body(t, 0x18, [
        (0, '<BBBB', (t.u32(0, 1), t.rng.choice((0, 0, 0, 1, 1, 2)), t.rng.choice((0, 0, 1)), t.rng.choice((0, 9, 13, 50, 100, 100)))),
        (0x10, '<i', t.rng.choice((0, 0x2700, 0x2800, 0x3C00, 0x3D00, 0x3E00, 0x3FFF, 0x1000))),
    ])
    return [w]


def charge_draw(t):
    t.shallow = True
    _ships(t)
    c = _Calls(t)
    _sprites(c)
    _matrix(c)
    w = _body(t, 0x18, [
        (0, '<BBBB', (t.u32(0, 1), t.u32(0, 1), t.u32(0, 1), t.rng.choice((0, 0x20, 0x64, 0xFF)))),
        (0x04, '<3f', (t.rng.uniform(-30, 30), t.rng.uniform(-40, 40), t.rng.uniform(-2, 2))),
        (0x10, '<i', t.rng.getrandbits(16)), (0x14, '<I', t.rng.getrandbits(32)),
    ])
    return [w]


def ring_create(t):
    _ships(t)
    return [t.u32(0, 1)]


def ring_update(t):
    _ships(t)
    w = _body(t, 0x18, [
        (0, '<B', (t.u32(0, 1),)), (0x10, '<i', t.rng.choice((0x3E00, 0x3E00, 0x3E00, 0, 0x3D00, 0x3F00, 0x4000, 0x1000))),
    ])
    return [w]


def ring_draw(t):
    t.shallow = True
    _ships(t)
    c = _Calls(t)
    _sprites(c)
    w = _body(t, 0x18, [
        (0, '<B', (t.u32(0, 1),)), (0x04, '<3f', (t.rng.uniform(-30, 30), t.rng.uniform(-40, 40), 1.0)),
        (0x10, '<i', t.rng.choice((0x1400, 0x3000, 0x1400, 0x3000, 0, 0x1000, 0x3FFF, 0x5000, -0x3000))),
        (0x14, '<I', t.rng.getrandbits(32)),
    ])
    return [w]
