"""tests for match/src/bolt.c (tools/difftest.py; match/GUIDE.md says how they are written)"""
import struct

STAGE_FLAGS = 0x8C1E7D50             # stage_state_q +0x2C

SIGS = {
    'task_create': 'ppii>p', 'task_end': 'p', 'njPushMatrixEx': '', 'njPopMatrixEx': '', 'njUnitMatrix': 'p',
    'polar_point': 'fip', 'area_probe': 'p>i', 'FUN_8c090d34': 'p', 'FUN_8c09093c': 'p', 'FUN_8c091028': 'p',
    'bolt_create': 'iiippi', 'bolt_aim': 'fiiipi',
}


def _work(t, n, fields=()):
    """a task's work: its 0x18-byte header before it, then n bytes with the fields (offset, format, values)"""
    addr = t.bytes(bytes(0x18))
    b = bytearray(n)
    for off, fmt, vals in fields:
        struct.pack_into(fmt, b, off, *vals)
    t.bytes(bytes(b))
    return addr + 0x18


def _speed(t):
    return (t.rng.uniform(-3, 3), t.rng.uniform(-3, 3), t.rng.uniform(-0.5, 0.5))


def _update_work(t, n):
    """a bolt's or a wisp's work for its update: the field's edges hit exactly on some calls (the margin is exact)"""
    bound = t.rng.choice((0.0, 0.0, 1.5, 10.0))
    mode = t.u32(0, 6)      # 0 past the x edge, 1 past the y edge, 2 anim ended, 3-6 exactly on an edge, else flying
    x = t.rng.uniform(-29, 29)
    y = t.rng.uniform(-39, 39)
    if mode == 0:
        x = t.rng.choice((-40.0, 40.0, -31.0, 35.0))
    if mode == 1:
        y = t.rng.choice((-45.0, 45.0))
    if mode == 3:
        x = -30.0 - bound
    if mode == 4:
        x = 30.0 + bound
    if mode == 5:
        y = -40.0 - bound
    if mode == 6:
        y = 40.0 + bound
    anim_short = 0 if mode == 2 else t.u32(1, 3)
    return n, [
        (0, '<2f', (x, y)),
        (0x10, '<3f', _speed(t)),
        (0x1C, '<f', (bound,)),
        (0x20 + 2, '<B', (t.rng.choice((0, 0, 1, 2)),)),
        (0x20 + 3, '<B', (t.rng.choice((0, 0, 0, 1)),)),
        (0x20 + 4, '<B', (t.rng.choice((0, 0, 1, 0xFF)),)),
        (0x28, '<h', (anim_short,)),
        (0x60, '<B', (t.u32(0, 3),)),
        (0x61, '<B', (t.u32(0, 255),)),
    ]


def bolt_update(t):
    t.poke8(STAGE_FLAGS, t.rng.choice((0, 0, 2, 1, 0x2C, 0x0E)))
    t.shallow = True
    t.ret = None
    n, fields = _update_work(t, 0x74)
    return [_work(t, n, fields=fields)]


def bolt_create(t):
    t.ret = 'r0'
    pos = t.floats(3, -30.0, 30.0)
    if t.u32(0, 2) == 0:
        t.poke32(pos + 8, 0)                                 # z 0: the size 1.0005
    vel = t.floats(3, -3.0, 3.0)
    return [t.rng.choice((0x10404, 0x10504, 0x10508, 0x10300)), t.rng.choice((0, 0, 1, 2)), t.u32(0, 255), pos,
            vel, t.u32(0, 0xFFFF)]


def bolt_aim(t):
    t.shallow = True
    t.ret = None
    pos = t.floats(3, -30.0, 30.0)
    return [t.f(0.5, 6.0), t.rng.choice((0x10404, 0x10504, 0x10508)), t.rng.choice((0, 2)), t.u32(0, 255), pos,
            t.u32(0, 0xFFFF)]


def bolt_aim_a(t):
    t.shallow = True
    t.ret = None
    return [t.f(0.5, 6.0), t.u32(0, 255), t.floats(3, -30.0, 30.0), t.u32(0, 0xFFFF)]


def bolt_fire(t):
    t.ret = None
    return [t.u32(0, 255), t.floats(3, -30.0, 30.0), t.floats(3, -3.0, 3.0), t.u32(0, 0xFFFF)]


def bolt_aim_b(t):
    t.shallow = True
    t.ret = None
    return [t.f(0.5, 6.0), t.u32(0, 255), t.floats(3, -30.0, 30.0), t.u32(0, 0xFFFF)]


def bolt_aim_c(t):
    t.shallow = True
    t.ret = None
    return [t.f(0.5, 6.0), t.u32(0, 255), t.floats(3, -30.0, 30.0), t.u32(0, 0xFFFF)]
