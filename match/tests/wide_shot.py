"""tests for match/src/wide_shot.c (tools/difftest.py; match/GUIDE.md says how they are written). The matrix calls and the
model draw are recorders (the draw is not run); area_add and task_end are recorders; box_init and the task's maker are
the game's own; the camera is poked."""
import struct

from model import _Calls

FRAME_TIME = 0x8C200DF4            # DAT_8c200df4: the frame's time (outside the program image: poked)

CAMERA_PTR = 0x8C1E7E90
_CALLS = [0]


def _a(name):
    from main import _addr
    return _addr(name)


def _camera(t):
    b = bytearray(t.rng.getrandbits(8) for _ in range(0x18))
    struct.pack_into('<i', b, 8, t.rng.randint(100, 900))
    t.poke32(CAMERA_PTR, t.bytes(bytes(b)))


def wide_shot_draw(t):
    _camera(t)
    c = _Calls(t)
    c.replace(_a('model_draw'), 'ii', 0, tag=1)
    c.replace(_a('njPushMatrixEx'), '', 0, tag=2)
    c.replace(_a('njTranslate'), 'ifff', 0, tag=3)
    c.replace(_a('njRotateX'), 'pi', 0, tag=4)
    c.replace(_a('njPopMatrixEx'), '', 0, tag=5)
    w = bytearray(t.rng.getrandbits(8) for _ in range(0x5C))
    struct.pack_into('<3f', w, 8, t.rng.uniform(-100, 100), t.rng.uniform(-100, 100), t.rng.uniform(-100, 100))
    struct.pack_into('<I', w, 0, 0x90000 + t.u32(0, 8))
    t.ret = None
    return [t.bytes(bytes(0x18) + bytes(w)) + 0x18]


def wide_shot_step(t):
    """a shot: its height below -142.5 or not, its boxes on or off"""
    c = _Calls(t)
    c.replace(_a('area_add'), 'pp', tag=1)
    c.replace(_a('task_end'), 'p', 0, tag=2)
    t.pokef(FRAME_TIME, t.rng.uniform(0.05, 0.5))
    w = bytearray(t.rng.getrandbits(8) for _ in range(0x5C))
    struct.pack_into('<f', w, 0x0C, t.rng.choice((-150.0, -142.5, -120.0, 0.0)))
    w[4] = t.rng.choice((0, 1))
    t.ret = None
    return [t.bytes(bytes(0x18) + bytes(w)) + 0x18]


def _src(t, kind):
    s = bytearray(t.rng.getrandbits(8) for _ in range(0x40))
    struct.pack_into('<f', s, 4, t.rng.uniform(-100, 100))
    s[0x38] = kind
    return t.bytes(bytes(s))


def wide_shot_make(t):
    """a shot's record: kinds 0 to 5 (and one beyond: its model stays as the task gave it)"""
    _CALLS[0] += 1
    t.ret = None
    return [_src(t, _CALLS[0] % 7)]


def wide_shot_fire(t):
    """the record the fire builds (all 16 words of it noted by a recorder for wide_shot_make, which is not run here)"""
    c = _Calls(t)
    c.replace(_a('wide_shot_make'), 'p', mem=[(0, 16, 0, 4)])
    t.ret = None
    return [t.u32(0, 5), t.f(-100, 100)]
