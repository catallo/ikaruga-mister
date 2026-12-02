"""tests for match/src/follow_fx.c (tools/difftest.py; match/GUIDE.md says how they are written)"""
import struct

from common import ARENA

CAM = 0x8C1E7E90

SIGS = {
    'task_create': 'ppii>p', 'task_end': 'p', 'rand16': '>i', 'track_start': 'pp', 'track_step': 'p>i',
    'njPushMatrixEx': '', 'njPopMatrixEx': '', 'njTranslate': 'pfff', 'sprite_draw_here_z': 'fiib8i',
}


def _steps(t):
    """a track's table: 1 to 3 steps (value, hold and flags); the last one ends, or starts again, or goes on"""
    n = t.u32(1, 3)
    end = t.rng.choice((0x80000000, 0x40000000, 0))
    w = []
    for i in range(n):
        flags = t.rng.choice((0, 0, 0x40000000)) if i + 1 < n else end
        w += [t.u32(0, 0xFFFFFFFF), flags | t.u32(0, 3)]
    return t.words(w)


def _follow(t):
    """a follow's work (0x38 bytes) with its header before it: an owner (maybe ended, maybe none) and a place"""
    k = t.u32(0, 4)
    b = bytearray(0x38)
    b[0] = t.u32(0, 255)
    place = t.floats(3, -30, 30)
    owner = 0 if k == 1 else t.bytes(bytes((0, 1 if k == 0 else 0)) + bytes(0x16 + 0x10)) + 0x18
    struct.pack_into('<IHH', b, 4, _steps(t), t.u32(0, 2), t.u32(0, 3))     # a track: table, index, hold
    struct.pack_into('<i', b, 8, t.u32(0, 0xFFFF))
    struct.pack_into('<2f', b, 0x10, t.rng.uniform(-2, 2), t.rng.uniform(-2, 2))
    struct.pack_into('<I', b, 0x18, t.rng.getrandbits(32))
    struct.pack_into('<II', b, 0x1C, owner, place)
    struct.pack_into('<3f', b, 0x24, t.rng.uniform(-30, 30), t.rng.uniform(-40, 40), t.rng.uniform(-2, 2))
    struct.pack_into('<f', b, 0x30, t.rng.choice((1.001, 1.0001)))
    struct.pack_into('<i', b, 0x34, t.rng.randint(-0x8000, 0x8000))
    return t.bytes(bytes(0x18) + bytes(b)) + 0x18


def follow_draw(t):
    cam = t.bytes(bytes(0x20))
    t.poke32(cam + 8, t.rng.randint(-500, 500) & 0xFFFFFFFF)
    t.poke32(CAM, cam)
    t.shallow = True
    t.ret = None
    return [_follow(t)]


def follow_update(t):
    t.ret = None
    return [_follow(t)]


def follow_create(t):
    owner = 0 if t.u32(0, 2) == 0 else t.bytes(bytes(0x40)) + 0x18
    scale = 0 if t.u32(0, 1) == 0 else t.floats(2, -2, 2)
    return [t.rng.choice((0, 1, 2, 3, 0x80, 0x81, 0x82, 0x83)) | t.u32(0, 0x7C) & 0x7C, t.rng.getrandbits(32), owner,
            t.floats(3, -30, 30), scale, t.rng.randint(-0x8000, 0x7FFF)]


UNREACHED = {'follow_create': 'the switch on kind & 3 tests 0, 1, 2 and 3: the branch after the last test (none) cannot be taken'}
