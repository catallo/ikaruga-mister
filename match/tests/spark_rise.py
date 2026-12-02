"""tests for match/src/spark_rise.c (tools/difftest.py; match/GUIDE.md says how they are written). spark_rise_step runs deep
(njCos and rand16 are the game's own); task_end is noted with its argument. spark_rise_make's task_create is a recorder that
answers the made work, or 0 (the no-memory path); the draw's Ninja and sprite calls are shallow and noted with their
arguments, with the camera's distance poked."""
import struct

from model import _Calls as _Base

CAM = 0x8C1E7E90                    # DAT_8c1e7e90: the camera's work (dist at +8)
SIGS = {
    'task_create': 'ppii>p', 'task_end': 'p', 'njPushMatrixEx': '', 'njPopMatrixEx': '', 'njTranslate': 'pfff',
    'sprite_draw_here': 'iib8i', 'sprite_draw_here_z': 'fiib8i',
}
_CALLS = {'make': 0, 'step': 0, 'draw': 0}


def _a(name):
    from main import _addr
    return _addr(name)


def _work(t, state, alpha, scale, angle, frame, flags=None):
    """a spark's work (0x28 bytes) with its header before it: place, scale, speed, size, flags, state, alpha, frame,
    angle and rnd set"""
    b = bytearray(t.rng.getrandbits(8) for _ in range(0x28))
    struct.pack_into('<3f', b, 0, t.rng.uniform(-30, 30), t.rng.uniform(-40, 40), t.rng.uniform(-2, 2))
    struct.pack_into('<f', b, 0x0C, scale)
    struct.pack_into('<f', b, 0x10, t.rng.uniform(-1.0, 1.0))
    struct.pack_into('<f', b, 0x14, t.rng.uniform(0.5, 2.0))
    struct.pack_into('<I', b, 0x18, flags if flags is not None else t.rng.choice((0x870000, 0x840000)))
    b[0x1C] = state
    b[0x1D] = alpha
    struct.pack_into('<H', b, 0x1E, frame)
    struct.pack_into('<I', b, 0x20, t.rng.getrandbits(32))
    struct.pack_into('<i', b, 0x24, angle)
    return _put(t, b)


def _put(t, b):
    """the work's bytes, with the task's header (0x18 bytes) before them: the work's address"""
    t.bytes(bytes(0x18))
    return t.bytes(bytes(b))


# (state, alpha, scale, angle, frame) cases: each branch of the step goes both ways over the 25 calls
STEP_CASES = [
    (0, 0x10, 1.0, 0, 0), (0, 0xF0, -0.5, 0, 1), (0, 0xF7, 0.03, 0, 2), (0, 0xFF, 1.0, 0, 3),
    (0, 0xF6, 1.0, 0, 0), (0, 0x10, 0.0, 0, 1),
    (1, 8, 0.0, 0, 0), (1, 9, 0.0, 0x3FF0, 1), (1, 0x40, 0.0, 0x4000, 2), (1, 0x80, 0.0, 0x2000, 4),
    (2, 5, 0.0, 0, 3),
]


def spark_rise_step(t):
    t.ret = None
    _CALLS['step'] += 1
    c = STEP_CASES[_CALLS['step'] % len(STEP_CASES)]
    return [_work(t, *c)]


def spark_rise_make(t):
    """the record's place, the size (fr4), the kind (0 or not): the made work (its header before it) or 0"""
    t.ret = None
    _CALLS['make'] += 1
    kind = _CALLS['make'] % 2
    room = t.buf(0x18 + 0x28)
    made = room + 0x18 if _CALLS['make'] % 5 else 0
    c = _Base(t)
    c.replace(_a('task_create'), 'ppii>p', ret=made, tag=1)
    at = t.floats(3)
    return [t.f(0.5, 3.0), kind, at]


def _cam(t):
    cam = t.bytes(bytes(0x20))
    t.poke32(cam + 8, t.rng.randint(-500, 500) & 0xFFFFFFFF)
    t.poke32(CAM, cam)


def spark_rise_draw(t):
    """the spark's scale 0 or over (the first sprite is drawn only over 0)"""
    t.shallow = True
    _CALLS['draw'] += 1
    _cam(t)
    w = _work(t, _CALLS['draw'] % 2, t.u32(0, 255), 1.0 if _CALLS['draw'] % 3 else 0.0, t.u32(0, 0x8000), 0)
    return [w]
