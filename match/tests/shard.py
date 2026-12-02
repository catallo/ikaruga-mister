"""tests for match/src/shard.c (tools/difftest.py; match/GUIDE.md says how they are written)"""
import struct

CAM = 0x8C1E7E90

SIGS = {
    'task_create': 'ppii>p', 'task_end': 'p', 'motion_step': 'iiipf>i', 'njPushMatrixEx': '', 'njPopMatrixEx': '',
    'njTranslate': 'pfff', 'njRotateX': 'pi', 'njRotateY': 'pi', 'njRotateZ': 'pi', 'model_draw_motion': 'fiii>i',
}


def _work(t, fields):
    """a shard's work: its 0x18-byte header before it, then 0x28 bytes with the fields (offset, format, values)"""
    addr = t.bytes(bytes(0x18))
    b = bytearray(0x28)
    for off, fmt, vals in fields:
        struct.pack_into(fmt, b, off, *vals)
    t.bytes(bytes(b))
    return addr + 0x18


def _speed(t):
    return (t.rng.uniform(-3, 3), t.rng.uniform(-3, 3))


def shard_update(t):
    t.shallow = True
    t.ret = None
    mode = t.u32(0, 3)     # 0 flying (above the ground, motion not ended), 1 on the ground, 2 hit, 3 ended in the air
    y = t.rng.uniform(-50, 50)
    if mode == 1:
        y = t.rng.choice((0.0, -2.0, -0.0))
    if mode == 3:
        y = t.rng.choice((0.0, 5.0, 0.0))
    vx, vy = _speed(t)
    fields = [
        (0x00, '<B', (1 if mode == 2 else 0,)),
        (0x01, '<B', (0 if mode in (0, 1) else 1,)),
        (0x04, '<B', (t.u32(0, 7),)),
        (0x05, '<B', (t.u32(0, 3),)),
        (0x0C, '<3f', (t.rng.uniform(-30, 30), y, 0.0)),
        (0x1C, '<f', (t.rng.uniform(0, 5),)),
        (0x20, '<f', (vy,)),
        (0x24, '<f', (vx,)),
    ]
    return [_work(t, fields)]


def shard_draw(t):
    cam = t.bytes(bytes(0x20))
    t.poke32(cam + 8, t.rng.randint(-500, 500) & 0xFFFFFFFF)     # the camera's dist
    t.poke32(CAM, cam)
    t.shallow = True
    t.ret = None
    fields = [
        (0x02, '<B', (t.u32(0, 1),)),
        (0x05, '<B', (t.u32(0, 3),)),
        (0x0C, '<3f', (t.rng.uniform(-30, 30), t.rng.uniform(-30, 30), t.rng.uniform(-30, 30))),
        (0x18, '<i', (t.u32(0, 0xFFFF),)),
        (0x1C, '<f', (t.rng.uniform(0, 5),)),
    ]
    return [_work(t, fields)]


def shard_create(t):
    t.ret = 'r0'
    b = bytearray(0x39)
    struct.pack_into('<3f', b, 0, t.rng.uniform(-30, 30), t.rng.uniform(-30, 30), t.rng.uniform(-30, 30))
    struct.pack_into('<2f', b, 0x18, *_speed(t))
    b[0x38] = t.u32(0, 1)
    return [t.bytes(bytes(b))]
