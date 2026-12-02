"""tests for match/src/zap_spark.c (tools/difftest.py; match/GUIDE.md says how they are written). A spark's work and its
zap's are built here (the zap's 0x18-byte header before it, dying at +1). The matrix calls, the model draw, the sounds,
the bullet, the task end and the areas are recorders (_Calls) that note their arguments; rand16 and box_init run as the
game's. The camera's distance and the ship's place (the pointer, poked) are set here."""
import struct

from model import _Calls
from main import _addr

TASK_CREATE = 0x8C079314
TASK_END = 0x8C079474
AREA_ADD = 0x8C08B0A4
BULLET_CREATE = 0x8C08B5FC
SND_SHOT_PLAY = 0x8C07E1B0
MODEL_DRAW_MOTION = 0x8C07AF18
CAM = 0x8C1E7E90
PLAYER = 0x8C200DF8
SIGS = {'task_create': 'ppii>p', 'task_end': 'p', 'area_add': 'pp', 'snd_shot_play': 'pi>i',
        'bullet_create': 'ip-iifff>p', 'model_draw_motion': 'fiii>i'}
_CALLS = [0]


def _next():
    """the call's number, 0 to 24 over the 25 calls"""
    _CALLS[0] += 1
    return (_CALLS[0] - 1) % 25


def _zap(t, dying=0, frame=None, pos=None):
    """a zap's work: its header (dying at +1), 0x4C bytes with its frame at +0x48 and its place at +0x38"""
    hdr = bytearray(0x18)
    hdr[1] = dying
    w = bytearray(t.rng.getrandbits(8) for _ in range(0x4C))
    struct.pack_into('<f', w, 0x48, t.rng.uniform(0, 4) if frame is None else frame)
    if pos is None:
        pos = (t.rng.uniform(-50, 50), t.rng.uniform(-50, 50), t.rng.uniform(-5, 5))
    struct.pack_into('<3f', w, 0x38, *pos)
    a = t.bytes(bytes(hdr))
    t.bytes(bytes(w))
    return a + 0x18


def _spark(t, zap, culled=0, off=0.0):
    """a spark's work (0x30 bytes): its zap, its culled flag and offset; its place and box are junk"""
    w = bytearray(t.rng.getrandbits(8) for _ in range(0x30))
    struct.pack_into('<I', w, 0, zap)
    w[4] = culled
    struct.pack_into('<f', w, 8, off)
    struct.pack_into('<3f', w, 0xC, t.rng.uniform(-60, 60), t.rng.uniform(-60, 60), t.rng.uniform(-5, 5))
    return t.bytes(bytes(w))


def _ship(t, x, y):
    """the ship's work: its place at +0x40 and +0x44 (the sparks test their distance from it)"""
    b = bytearray(t.rng.getrandbits(8) for _ in range(0x60))
    struct.pack_into('<2f', b, 0x40, x, y)
    return t.bytes(bytes(b))


# -- zap_spark_draw ---------------------------------------------------------------------------------------------
def zap_spark_draw(t):
    t.ret = None
    k = _next()
    c = _Calls(t)
    c.replace(_addr('njPushMatrixEx'), '', 0, tag=1)
    c.replace(_addr('njTranslate'), 'ifff', 0, tag=2)
    c.replace(_addr('njRotateX'), 'pi', 0, tag=3)
    c.replace(_addr('njPopMatrixEx'), '', 0, tag=4)
    c.replace(MODEL_DRAW_MOTION, 'fiii>i', ret=k % 2, tag=5)
    cam = t.bytes(bytes(t.rng.getrandbits(8) for _ in range(0x20)))
    t.poke32(CAM, cam)
    t.poke32(cam + 8, t.rng.randint(-600, 600) & 0xFFFFFFFF)
    z = _zap(t)
    return [_spark(t, z, culled=t.rng.choice((0, 1)))]


# -- zap_spark_update -------------------------------------------------------------------------------------------
def zap_spark_update(t):
    """k 0: its zap has ended (the spark ends). Else near the ship (a bullet, a shot sound, the ship's hit count up,
    the spark ends) on k % 3 == 1 unless there is no ship (k % 5 == 4); far from it, its area is added when it was drawn
    (culled 0) and not when it was not (culled 1). k % 2 is the culled flag"""
    t.ret = None
    k = _next()
    c = _Calls(t)
    c.replace(TASK_END, 'p', tag=1)
    c.replace(AREA_ADD, 'pp', tag=2)
    c.replace(BULLET_CREATE, 'ip-iifff', 0, tag=3)   # its velocity is a zero on the routine's own stack: not noted
    c.replace(SND_SHOT_PLAY, 'pi>i', 0, tag=4)
    off = t.rng.uniform(-8, 8)
    zx, zy, zz = t.rng.uniform(-50, 50), t.rng.uniform(-50, 50), t.rng.uniform(-5, 5)
    z = _zap(t, dying=1 if k == 0 else 0, pos=(zx, zy, zz))
    sx, sy = zx + off, zy                                          # the spark's place
    near = k % 3 == 1 and k % 5 != 4
    dx, dy = (1.0, 1.5) if near else (30.0, 30.0)
    if k % 5 == 4:
        t.poke32(PLAYER, 0)                                        # no ship
    else:
        t.poke32(PLAYER, _ship(t, sx + dx, sy + dy))
    return [_spark(t, z, culled=k % 2, off=off)]


# -- zap_spark_make ---------------------------------------------------------------------------------------------
def zap_spark_make(t):
    t.ret = None
    k = _next()
    c = _Calls(t)
    arm = t.buf(0x30)
    c.replace(TASK_CREATE, 'ppii>p', ret=0 if k % 6 == 5 else arm, tag=1)
    z = _zap(t)
    return [z, t.f(-8, 8)]
