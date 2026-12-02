"""tests for match/src/shot_pair.c (tools/difftest.py; match/GUIDE.md says how they are written). The matrix calls and
the task and box makers run as the game's own; model_draw, area_add and task_end are recorders (the draw is not run);
the camera and the stage position are poked."""
import struct

from model import _Calls

SIGS = {'model_draw': 'ii', 'njPushMatrixEx': '', 'njTranslate': 'ifff', 'njRotateX': 'ii', 'njPopMatrixEx': ''}

FRAME_TIME = 0x8C200DF4            # DAT_8c200df4: the frame's time (outside the program image: poked)

_CALLS = [0]

CAMERA_PTR = 0x8C1E7E90             # DAT_8c1e7e90: the camera's work (its distance at +8)
STAGE_POS = 0x8C1E7D64              # stage_pos


def _a(name):
    from main import _addr
    return _addr(name)


def _camera(t):
    b = bytearray(t.rng.getrandbits(8) for _ in range(0x18))
    struct.pack_into('<i', b, 8, t.rng.randint(100, 900))
    t.poke32(CAMERA_PTR, t.bytes(bytes(b)))


def _pair(t, y=None, kind=None):
    """a shot pair's work: its kind, heights (y from -120 to 20 unless given), the rest junk"""
    b = bytearray(t.rng.getrandbits(8) for _ in range(0x4C))
    struct.pack_into('<3f', b, 0, t.rng.uniform(-200, 200), t.rng.uniform(-200, 200), 0.0)
    b[0] = t.u32(0, 5) if kind is None else kind
    y = t.rng.uniform(-120, 20) if y is None else y
    struct.pack_into('<f', b, 8, y)
    struct.pack_into('<f', b, 0x14, y + t.rng.uniform(-3, 3))
    return t.bytes(bytes(0x18) + bytes(b)) + 0x18     # the task header (0x18) before the work


def _src(t):
    b = bytearray(t.rng.getrandbits(8) for _ in range(0x40))
    struct.pack_into('<3f', b, 0, t.rng.uniform(-200, 200), t.rng.uniform(-120, 20), 0.0)
    struct.pack_into('<2f', b, 0x18, t.rng.uniform(-100, 100), t.rng.uniform(-100, 100))
    b[0x38] = t.u32(0, 5)
    return t.bytes(bytes(b))


MODELS = 0x8C0EE858                 # DAT_8c0ee858: the four models (poked: the test image has them only as the disc does)


def shot_pair_draw(t):
    """a pair with its kind 0 (not drawn) or 1 to 4 (its model at its height, from the camera). Shallow: the callees'
    arguments are noted, so the model each kind draws (the table's entry for it) is compared"""
    for i, m in enumerate((0x90004, 0x90003, 0x90005, 0x90005)):
        t.poke32(MODELS + 4 * i, m)
    _camera(t)
    t.shallow = True
    t.ret = None
    _CALLS[0] += 1
    return [_pair(t, kind=_CALLS[0] % 5)]


def shot_pair_step(t):
    """a pair with its height at -80 or above (both ways) and below"""
    c = _Calls(t)
    c.replace(_a('area_add'), 'pp', tag=1)
    c.replace(_a('task_end'), 'p', 0, tag=2)
    t.pokef(FRAME_TIME, t.rng.uniform(0.05, 0.5))
    y = t.rng.choice((-100.0, -80.0, -81.0, -60.0, 5.0))
    t.ret = None
    return [_pair(t, y)]


def shot_pair_spawn(t):
    """a made pair, its update the step or the limit step; or none (no room, by the game's allocator)"""
    upd = _a('shot_pair_step') if t.u32(0, 1) else _a('shot_pair_limit_step')
    t.ret = None
    return [upd, _src(t)]


def shot_pair_make(t):
    t.ret = None
    return [_src(t)]


def shot_pair_limit_step(t):
    """the stage position before or after 420, the pair's height"""
    c = _Calls(t)
    c.replace(_a('area_add'), 'pp', tag=1)
    c.replace(_a('task_end'), 'p', 0, tag=2)
    t.pokef(STAGE_POS, t.rng.choice((300.0, 420.0, 421.0, 500.0)))
    t.ret = None
    return [_pair(t, t.rng.choice((-100.0, -80.0, -30.0)))]


def shot_pair_limit_make(t):
    t.ret = None
    return [_src(t)]


def shot_pair_fire(t):
    """a kind, the place and the two x's; the record it builds is noted by a recorder for shot_pair_make (not run)"""
    c = _Calls(t)
    c.replace(_a('shot_pair_make'), 'p', mem=[(0, 16, 0, 4)])
    t.ret = None
    return [t.u32(0, 5), t.floats(3, -200, 200), t.f(-100, 100), t.f(-100, 100)]
