"""tests for match/src/camera.c (tools/difftest.py; match/GUIDE.md says how they are written). The camera's
work is DAT_8c1e7e90 (camera.h); its callees are the SDK's matrix routines, noted, not run (shallow)."""
import struct

from model import _Calls

CAM, TASK_CREATE = 0x8C1E7E90, 0x8C079314
SIGS = {
    'njPushMatrixEx': '', 'njPopMatrixEx': '', 'njRotateX': 'pi', 'njRotateY': 'pi', 'njRotateZ': 'pi',
    'njTranslate': 'pfff', 'njTranslateEx': 'p', 'njCalcPointEx': 'pp', 'njUnitMatrix': 'p', 'njGetMatrix': 'p',
    'njSetMatrix': 'pp', 'njSetPerspective': 'i', 'FUN_8c07cda8': 'iiii', 'tween_float_start': 'fippi>p',
    'task_create': 'ppii>p', 'cam_place': 'p', 'cam_view_matrix': 'p',
}


def _work(t, parent=None, goal=None, frac=None):
    """the camera's work (0xA8 bytes, a task header before it): the header, its place, angles, path, goal"""
    f = t.rng.uniform
    b = bytearray(t.rng.getrandbits(8) for _ in range(0xA8))
    b[0] = t.u32(0, 1)                                       # on
    b[1] = 0
    struct.pack_into('<i', b, 4, 0x2000)
    struct.pack_into('<i', b, 8, t.rng.randint(-500, 500))   # dist (not used here)
    struct.pack_into('<i', b, 0x2C, t.rng.choice((0x4000, 0x2000, 0x3000)))
    struct.pack_into('<4i', b, 0x10, *[t.rng.randint(-30000, 30000) for _ in range(4)])
    struct.pack_into('<3f', b, 0x20, f(-30, 30), f(-30, 30), f(-30, 30))
    struct.pack_into('<3f', b, 0x74, f(-5, 5), f(-5, 5), f(-5, 5))
    struct.pack_into('<4i', b, 0x80, *[t.rng.randint(-30000, 30000) for _ in range(4)])
    struct.pack_into('<i', b, 0x90, t.rng.choice((0x4000, 0x2000, 0x1000)))
    struct.pack_into('<f', b, 0x94, f(-200, 200))
    struct.pack_into('<I', b, 0x70, parent or 0)
    struct.pack_into('<I', b, 0x98, goal or 0)
    struct.pack_into('<f', b, 0x9C, frac if frac is not None else 0.0)
    struct.pack_into('<I', b, 0xA0, 0x5A5A)
    struct.pack_into('<I', b, 0xA4, 0x5A5A)
    return t.bytes(bytes(bytes(0x18) + bytes(b))) + 0x18


def _vec(t):
    return t.bytes(struct.pack('<3f', t.rng.uniform(-30, 30), t.rng.uniform(-30, 30), t.rng.uniform(-30, 30)))


def _goal(t):
    """a CamGoal: four angles, then the place"""
    f = t.rng.uniform
    return t.bytes(struct.pack('<4i3f', *[t.rng.randint(-30000, 30000) for _ in range(4)],
                               f(-30, 30), f(-30, 30), f(-30, 30)))


def _cam(t, on=None):
    """the work the camera's global points at, for the routines that read DAT_8c1e7e90 (no header needed)"""
    b = bytearray(t.rng.getrandbits(8) for _ in range(0xA8))
    b[0] = on if on is not None else t.u32(0, 1)
    struct.pack_into('<i', b, 4, t.rng.choice((0x2000, 0x1000, 0x4000)))
    struct.pack_into('<f', b, 0x9C, t.rng.uniform(0, 1))
    return t.bytes(bytes(b))


def cam_place(t):
    t.shallow = True
    p = _vec(t) if t.u32(0, 1) else None
    return [_work(t, parent=p)]


def cam_view_matrix(t):
    t.shallow = True
    return [_work(t)]


def cam_update(t):
    t.shallow = True
    p = _vec(t) if t.u32(0, 1) else None
    frac = t.rng.choice((0.0, 0.0, -0.5, 0.25, 0.5, 1.0))
    goal = _goal(t)
    return [_work(t, parent=p, goal=goal, frac=frac)]


def cam_draw(t):
    t.shallow = True
    return [_work(t)]


def cam_set_goal(t):
    t.poke32(CAM, _cam(t))
    return [_goal(t)]


def cam_move(t):
    t.shallow = True
    t.ret = 'r0'
    t.poke32(CAM, _cam(t))
    return [t.u32(0, 120)]


def cam_draw_view(t):
    t.shallow = True
    t.poke32(CAM, _cam(t, on=t.rng.choice((0, 1, 1, 2, 255))))
    return [t.bytes(bytes(0x18))]


def cam_end(t):
    t.poke32(CAM, _cam(t))
    return []


def stage_cam_create_q(t):
    """task_create is a recorder that returns a block of junk (so every field the create sets must be set)"""
    c = _Calls(t)
    junk = bytes(t.rng.getrandbits(8) for _ in range(0x18 + 0xA8))
    c.replace(TASK_CREATE, 'ppii>p', ret=t.bytes(junk) + 0x18, tag=1)
    p = _vec(t) if t.u32(0, 1) else 0
    return [p]
