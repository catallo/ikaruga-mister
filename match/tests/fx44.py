"""tests for match/src/fx44.c (tools/difftest.py; match/GUIDE.md says how they are written)"""
import struct

CAM = 0x8C1E7E90
SIGS = {
    'njPushMatrixEx': '', 'njPopMatrixEx': '', 'njTranslate': 'pfff', 'njTranslateEx': 'p',
    'sprite_draw_here_nearer': 'fiipi', 'sprite_draw_here_z': 'fiipi', 'sprite_draw_here': 'iipi',
}


def _work(t):
    """an effect's work (0x44 bytes) with its task header (0x18) before it; its fields made from random values"""
    b = bytearray(0x44)
    b[0:4] = struct.pack('<I', t.rng.getrandbits(32))
    struct.pack_into('<I', b, 4, t.u32(0, 0xFFFF))
    struct.pack_into('<2f', b, 0x0C, t.rng.uniform(0.5, 2.0), t.rng.uniform(0.5, 2.0))
    struct.pack_into('<I', b, 0x14, t.rng.getrandbits(32))
    struct.pack_into('<3f', b, 0x20, t.rng.uniform(-30, 30), t.rng.uniform(-40, 40), t.rng.uniform(-2, 2))
    struct.pack_into('<f', b, 0x38, t.rng.uniform(-3.0, 3.0))
    b[0x3C] = t.u32(0, 255)
    struct.pack_into('<I', b, 0x40, t.rng.getrandbits(32))
    return t.bytes(bytes(0x18) + bytes(b)) + 0x18


def _camera(t):
    cam = t.bytes(bytes(0x20))
    t.poke32(cam + 8, t.rng.randint(-500, 500) & 0xFFFFFFFF)
    t.poke32(CAM, cam)


def fx44_draw_near(t):
    _camera(t)
    t.shallow = True
    t.ret = None
    return [_work(t)]


def fx44_draw_z(t):
    _camera(t)
    t.shallow = True
    t.ret = None
    return [_work(t)]


def fx44_draw_here(t):
    t.shallow = True
    t.ret = None
    return [_work(t)]
