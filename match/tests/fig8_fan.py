"""tests for match/src/fig8_fan.c (tools/difftest.py; match/GUIDE.md says how they are written). A fan's work is 0xE4
bytes, its task header (0x18) before it. The fan's model nodes, its hit object (obj_init) and its step are recorded
(_Calls) where a test needs their results; njGetMatrix runs as the game's own; point_to_field is a recorder (its point is noted, its place put)."""
import struct

from model import _Calls
from main import _addr

MODEL_NODES_CLOSE, MODEL_NODES_OPEN, SND_MIDI_STOP = 0x8C07ACD8, 0x8C07AC60, 0x8C07DE1C
TASK_CREATE, OBJ_INIT, SPARK_FAN_STEP = 0x8C079314, 0x8C08A394, 0x8C0C6488
STAGE_SETTING = 0x8C174E18
POINT_TO_FIELD = 0x8C079640
ORIGIN = 0x8C114614


def _work(t, w=None):
    hdr = bytes(0x18)
    if w is None:
        w = bytearray(t.rng.getrandbits(8) for _ in range(0xE4))
    return t.bytes(hdr + bytes(w)) + 0x18


def fig8_fan_before(t):
    """the hook: the matrix and the place (z 0) of a fan, from its origin (the three words the game keeps there are
    poked, so that each is read)"""
    t.ret = None
    for k in range(3):
        t.poke32(ORIGIN + 4 * k, struct.unpack('<I', struct.pack('<f', t.rng.uniform(-30, 30)))[0])
    c = _Calls(t)
    c.replace(POINT_TO_FIELD, 'pp', mem=((0, 3, 0, 4),),
              put=((1, [struct.unpack('<I', struct.pack('<f', t.rng.uniform(-30, 30)))[0] for _ in range(2)]),))
    return [_work(t)]


def fig8_fan_end(t):
    """the end: its model's nodes closed, and its port stopped if it has one (-1 has none)"""
    t.ret = None
    c = _Calls(t)
    c.replace(MODEL_NODES_CLOSE, 'p')
    c.replace(SND_MIDI_STOP, 'c')
    w = bytearray(t.rng.getrandbits(8) for _ in range(0xE4))
    w[0x06] = t.rng.choice((0xFF, 0, 1, 7))
    struct.pack_into('<I', w, 0x5C, t.rng.randrange(0x8C000000, 0x8CFFFFFF) & ~3)
    return [_work(t, w)]


def fig8_fan_make(t):
    """the make: the task and its model (or none without the task), its hit object and its step run, the stage's
    setting (0, 1, 2 or other) for its kind"""
    t.ret = None
    c = _Calls(t)
    made = t.buf(0x100)
    work = _work(t)
    c.replace(TASK_CREATE, 'ppii', ret=(work if t.rng.choice((0, 1, 1)) else 0))
    c.replace(MODEL_NODES_OPEN, 'i', ret=t.buf(0x200))
    team = t.rng.choice((0x35, 0x36))
    c.replace(OBJ_INIT, 'pchhpp', put=((0, [team << 16, 0x0001FFFF, 0x00010001]),))
    c.replace(SPARK_FAN_STEP, 'p')
    t.poke8(STAGE_SETTING, t.rng.choice((0, 1, 2, 3)))
    return [made, SPARK_FAN_STEP, t.rng.randrange(2), t.rng.randrange(256)]


CAM, STAGE_FLAGS, KILL_BURST, MOTION_STEP = 0x8C1E7E90, 0x8C1E7D50, 0x8C090394, 0x8C07CC64
MODEL_DRAW_NODES_MOTION, HIT_LIST_ADD, SPRITE_DRAW_HERE_Z = 0x8C07AE70, 0x8C08A5E4, 0x8C07B2C8


def fig8_fan_draw(t):
    """the draw: its matrix at its place, its model, its hit object and, by its kind, its sprites. The matrices and the
    random scale run as the game's own; the model, the hit list and the sprites are recorders (their arguments noted)"""
    t.ret = None
    c = _Calls(t)
    c.replace(_addr('njPushMatrixEx'), '', tag=1)
    c.replace(_addr('njPopMatrixEx'), '', tag=2)
    c.replace(_addr('njTranslate'), 'pfff', tag=3)
    c.replace(_addr('njRotateX'), 'pi', tag=4)
    c.replace(_addr('njRotateY'), 'pi', tag=5)
    c.replace(_addr('njRotateZ'), 'pi', tag=6)
    c.replace(_addr('njSetMatrix'), 'pp', tag=7)
    c.replace(MODEL_DRAW_NODES_MOTION, 'fiippi>i', tag=8)
    c.replace(HIT_LIST_ADD, 'ip', tag=9)
    c.replace(SPRITE_DRAW_HERE_Z, 'fiib8i', tag=10)
    cam = t.bytes(bytes(0x20))
    t.poke32(cam + 8, t.rng.randint(-500, 500) & 0xFFFFFFFF)
    t.poke32(CAM, cam)
    w = bytearray(t.rng.getrandbits(8) for _ in range(0xE4))
    struct.pack_into('<3f', w, 0x1C, *[t.rng.uniform(-30, 30) for _ in range(3)])
    struct.pack_into('<f', w, 0x18, t.rng.uniform(0, 60))
    struct.pack_into('<ii', w, 0x2C, t.rng.getrandbits(16), t.rng.getrandbits(16))
    struct.pack_into('<I', w, 0x5C, t.rng.randrange(0x8C000000, 0x8CFFFFFF) & ~3)
    w[0x14] = t.rng.choice((0, 1, 2, 3))
    w[0x16] = t.rng.randrange(4)
    return [_work(t, w)]


def fig8_fan_update(t):
    """the update: the controller's byte 0xB (set: a burst and the end), else the count, the step (0: the motion steps
    and the spin turns; else the end), and the stage's flag 4 (the count rises)"""
    t.ret = None
    c = _Calls(t)
    ob = bytearray(t.rng.getrandbits(8) for _ in range(0x20))
    ob[0x0B] = t.rng.choice((0, 0, 1, 0x80))
    owner = t.bytes(bytes(ob))
    c.replace(KILL_BURST, 'fippi', tag=2)
    c.replace(SPARK_FAN_STEP, 'p', ret=t.rng.choice((0, 1)), tag=3)
    c.replace(MOTION_STEP, 'iiipf>i', ret=t.rng.randint(0, 1), tag=4)
    t.poke8(STAGE_FLAGS, t.rng.choice((0, 4, 0xFB)))
    w = bytearray(t.rng.getrandbits(8) for _ in range(0xE4))
    struct.pack_into('<I', w, 0x00, owner)
    struct.pack_into('<I', w, 0xE0, SPARK_FAN_STEP)
    struct.pack_into('<3f', w, 0x1C, *[t.rng.uniform(-30, 30) for _ in range(3)])
    struct.pack_into('<f', w, 0x18, t.rng.uniform(0, 1))
    w[0x15] = t.rng.choice((0, 1, 3, 4, 5))
    w[0x16] = t.rng.randrange(4)
    return [_work(t, w)]
