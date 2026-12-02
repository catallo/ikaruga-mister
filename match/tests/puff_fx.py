"""tests for match/src/puff_fx.c (tools/difftest.py; match/GUIDE.md says how they are written)"""
import struct

CAM = 0x8C1E7E90                    # DAT_8c1e7e90: the camera's work (dist at +8)
SIGS = {
    'task_create': 'ppii>p', 'task_end': 'p', 'njPushMatrixEx': '', 'njPopMatrixEx': '', 'njTranslate': 'pfff',
    'sprite_draw_here_nearer': 'fiib8i',
}


def _work(t, life=None, flags=None):
    addr = t.bytes(bytes(0x18))
    b = bytearray(0x1C)
    b[0] = t.u32(0, 255) if life is None else life
    struct.pack_into('<I', b, 4, flags if flags is not None else t.rng.getrandbits(32))
    struct.pack_into('<3f', b, 8, t.rng.uniform(-30, 30), t.rng.uniform(-40, 40), t.rng.uniform(-2, 2))
    struct.pack_into('<2f', b, 0x14, t.rng.uniform(0.0, 2.0), t.rng.uniform(0.0, 2.0))
    t.bytes(bytes(b))
    return addr + 0x18


def _cam(t):
    cam = t.bytes(bytes(0x20))
    t.poke32(cam + 8, t.rng.randint(-500, 500) & 0xFFFFFFFF)
    t.poke32(CAM, cam)


CASES = [0]


def puff_grow_update(t):
    t.ret = None
    i = CASES[0]
    CASES[0] += 1
    if i % 2 == 0:
        return [_work(t, life=(0, 1, 19, 20)[(i // 2) % 4])]          # at or under 20: it ends
    return [_work(t, life=(21, 22, 255, t.u32(21, 255))[(i // 2) % 4])]


def puff_grow_draw(t):
    _cam(t)
    t.shallow = True
    t.ret = None
    return [_work(t)]


def puff_grow_create(t):
    t.ret = None
    return [t.u32(0, 1), t.floats(3, -30.0, 30.0)]


def puff_shrink_update(t):
    t.ret = None
    k = t.u32(0, 3)
    if k == 0:
        return [_work(t, life=5)]                    # 5 down by 5 is 0: it ends
    if k == 1:
        return [_work(t, life=t.u32(0, 4))]          # 0 to 4 wrap below 0 and go on
    return [_work(t, life=t.u32(6, 255))]


def puff_shrink_draw(t):
    _cam(t)
    t.shallow = True
    t.ret = None
    return [_work(t)]


def puff_shrink_create(t):
    t.ret = None
    return [t.u32(0, 1), t.u32(0, 255), t.floats(3, -30.0, 30.0)]
