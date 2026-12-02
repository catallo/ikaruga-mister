"""tests for match/src/wisp.c (tools/difftest.py; match/GUIDE.md says how they are written)"""
import struct

CAM = 0x8C1E7E90
G_FRAME = 0x8C174E00
STAGE_FLAGS = 0x8C1E7D50             # stage_state_q +0x2C

SIGS = {
    'task_create': 'ppii>p', 'task_end': 'p', 'njPushMatrixEx': '', 'njPopMatrixEx': '', 'njUnitMatrix': 'p',
    'njTranslate': 'pfff', 'polar_point': 'fip', 'area_probe': 'p>i', 'FUN_8c090d34': 'p', 'FUN_8c09093c': 'p',
    'FUN_8c08a5e4': 'ip', 'sprite_draw_here_z': 'fiipi', 'wisp_create': 'iipp>p', 'wisp_aim': 'fiiipi',
}


def _work(t, n, fields=()):
    """a task's work: its 0x18-byte header before it, then n bytes with the fields (offset, format, values)"""
    addr = t.bytes(bytes(0x18))
    b = bytearray(n)
    for off, fmt, vals in fields:
        struct.pack_into(fmt, b, off, *vals)
    t.bytes(bytes(b))
    return addr + 0x18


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


def _speed(t):
    return (t.rng.uniform(-3, 3), t.rng.uniform(-3, 3), t.rng.uniform(-0.5, 0.5))


def wisp_update(t):
    t.poke8(STAGE_FLAGS, t.rng.choice((0, 0, 2, 1, 0x2C, 0x0E)))
    t.shallow = True
    t.ret = None
    n, fields = _update_work(t, 0x68)
    return [_work(t, n, fields=fields)]


def wisp_draw(t):
    cam = t.bytes(bytes(0x20))
    t.poke32(cam + 8, t.rng.randint(-500, 500) & 0xFFFFFFFF)     # the camera's dist
    t.poke32(CAM, cam)
    t.poke32(G_FRAME, t.rng.getrandbits(32))
    t.shallow = True
    t.ret = None
    return [_work(t, 0x68, fields=[
        (0, '<3f', (t.rng.uniform(-30, 30), t.rng.uniform(-40, 40), t.rng.uniform(-2, 2))),
        (0x0C, '<f', (t.rng.uniform(0.5, 2.0),)),
        (0x20 + 2, '<B', (t.rng.choice((0, 1, 2, 3)),)),
        (0x60, '<B', (t.u32(0, 3),)),
        (0x64, '<i', (t.rng.randint(0x10300, 0x1030F),)),
    ])]


def wisp_create(t):
    t.ret = 'r0'
    pos = t.floats(3, -30.0, 30.0)
    if t.u32(0, 2) == 0:
        t.poke32(pos + 8, 0)                                 # z 0: the size 1.0005
    vel = t.floats(3, -3.0, 3.0)
    return [t.rng.choice((0x10300, 0x10308, 0x1030C, 0x10404)), t.u32(0, 255), pos, vel]


def wisp_aim(t):
    t.shallow = True
    t.ret = None
    return [t.f(0.5, 6.0), t.rng.choice((0x10300, 0x10308, 0x1030C)), t.u32(0, 255), t.floats(3, -30.0, 30.0),
            t.u32(0, 0xFFFF)]


def wisp_aim_a(t):
    t.shallow = True
    t.ret = None
    return [t.f(0.5, 6.0), t.u32(0, 255), t.floats(3, -30.0, 30.0), t.u32(0, 0xFFFF)]


def wisp_aim_b(t):
    t.shallow = True
    t.ret = None
    return [t.f(0.5, 6.0), t.u32(0, 255), t.floats(3, -30.0, 30.0), t.u32(0, 0xFFFF)]


def wisp_aim_c(t):
    t.shallow = True
    t.ret = None
    return [t.f(0.5, 6.0), t.u32(0, 255), t.floats(3, -30.0, 30.0), t.u32(0, 0xFFFF)]
