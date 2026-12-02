"""tests for match/src/fig8_spark.c (tools/difftest.py; match/GUIDE.md says how they are written). A spark's work is
0xA4 bytes with its task header before it; its hit object is at +0x64. The model draw, the hit list, the sprites, the
task and the aim and the hit object's make are recorders (_Calls) that log their arguments; the matrix calls, rand_f
and the camera's distance run as the game's own."""
import struct

from model import _Calls

CAM = 0x8C1E7E90
SHIPS = 0x8C1E7E88
MODEL_DRAW, HIT_LIST_ADD, SPRITE_DRAW_HERE_Z = 0x8C07AB1C, 0x8C08A5E4, 0x8C07B2C8
TASK_CREATE, AIM_PLAYER_INDEX, OBJ_INIT = 0x8C079314, 0x8C094524, 0x8C08A394

SIGS = {'njPushMatrixEx': '', 'njPopMatrixEx': '', 'njTranslate': 'pfff', 'njRotateX': 'pi', 'njRotateY': 'pi',
        'njRotateZ': 'pi', 'model_draw': 'ii>i', 'hit_list_add': 'ip', 'sprite_draw_here_z': 'fiib8i'}


def fig8_spark_draw(t):
    """the draw: its matrix, its model, its hit, and (with its flag) its two glow sprites. Shallow: the matrix, the
    model, the hit list and the sprites are noted with their arguments"""
    t.shallow = True
    t.ret = None
    cam = t.bytes(bytes(0x20))
    t.poke32(cam + 8, t.rng.randint(-500, 500) & 0xFFFFFFFF)
    t.poke32(CAM, cam)
    hdr = bytes(0x18)
    w = bytearray(t.rng.getrandbits(8) for _ in range(0xA4))
    struct.pack_into('<3f', w, 0x14, *[t.rng.uniform(-30, 30) for _ in range(3)])
    struct.pack_into('<f', w, 0x60, t.rng.uniform(0.5, 2.0))
    struct.pack_into('<2f', w, 0x58, t.rng.uniform(0.5, 2.0), t.rng.uniform(0.5, 2.0))
    struct.pack_into('<i', w, 0x20, t.rng.getrandbits(16))
    struct.pack_into('<i', w, 0x24, t.rng.getrandbits(16))
    w[0x03] = t.rng.choice((0, 1))
    w[0x04] = t.rng.choice((0, 1, 1))
    return [t.bytes(hdr + bytes(w)) + 0x18]


def fig8_spark_make(t):
    """the make: the task (or none), the nearest ship (0 or 1), its hit object's team by the kind's bit 0, and the
    kind's bit 7"""
    t.ret = None
    c = _Calls(t)
    # the new task's work is whatever the heap had there (junk): the make must set every field it sets
    work = t.bytes(bytes(0x18) + bytes(t.rng.getrandbits(8) for _ in range(0xA4))) + 0x18
    c.replace(TASK_CREATE, 'ppii', ret=(work if t.rng.choice((0, 1, 1)) else 0))
    c.replace(AIM_PLAYER_INDEX, 'p', ret=t.rng.randrange(2))
    team = t.rng.choice((0x35, 0x36))
    c.replace(OBJ_INIT, 'pchhpp', put=((0, [team << 16, 0x0001FFFF, 0x00010001]),))
    for k in range(2):
        ship = t.bytes(bytes(t.rng.getrandbits(8) for _ in range(0x100)))
        t.poke32(SHIPS + 4 * k, ship)
    place = t.floats(3, -30, 30)
    return [t.bytes(bytes(0xA4)) + 0x18, t.rng.randrange(256), place, t.rng.choice((0x6000, 0xA000)), t.f(0, 1), t.f(0, 2)]
