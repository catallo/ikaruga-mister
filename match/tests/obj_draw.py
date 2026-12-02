"""tests for match/src/obj_draw.c (tools/difftest.py; match/GUIDE.md says how they are written)"""
import struct

SIGS = {
    'obj_flags': 'ip>i', 'calc_point_rot': 'pp', 'light_point': 'ippff', 'model_draw': 'ii>i', 'model_draw_motion': 'fiii>i',
    'model_draw_nodes': 'iipp>i', 'model_draw_nodes_motion': 'fiippi>i',
}


def _obj(t):
    """an object's first 0x38 bytes and its scale: flags with bits 1 and 2 clear half the time, bit 0 of the byte
    at +2 either way, the nibble of +3 0 a fifth of the time; the place and the scale"""
    b = bytearray(0x40)
    flags = t.u32(0, 0xFFFF)
    if t.u32(0, 1):
        flags &= ~6
    b[0:2] = struct.pack('>H', flags)
    b[2] = t.u32(0, 0xFF) & (0xFE if t.u32(0, 1) else 0xFF)
    b[3] = t.u32(0, 0xFF) & (0xF0 if t.u32(0, 4) == 0 else 0xFF)
    struct.pack_into('<3f', b, 0x2C, t.rng.uniform(-30, 30), t.rng.uniform(-40, 40), t.rng.uniform(-2, 2))
    struct.pack_into('<f', b, 0x38, t.rng.uniform(0.1, 2.0))
    return t.bytes(bytes(b))


def _flags(t):
    return t.u32(0, 0xFFFFFFFF) & (0xFFFF0000 if t.u32(0, 1) else 0) | t.u32(0, 0xFFFF)


def obj_flags(t):
    t.shallow = True
    return [_flags(t), _obj(t)]


def obj_model_draw(t):
    t.shallow = True
    return [_flags(t), t.u32(0, 0xFFFF), _obj(t)]


def obj_model_draw_motion(t):
    t.shallow = True
    return [t.f(0.0, 40.0), _flags(t), t.u32(0, 0xFFFF), _obj(t), t.u32(0, 9)]


def obj_model_draw_nodes(t):
    t.shallow = True
    return [_flags(t), t.u32(0, 0xFFFF), _obj(t), t.buf(0x14), t.buf(4)]


def obj_model_draw_nodes_motion(t):
    t.shallow = True
    return [t.f(0.0, 40.0), _flags(t), t.u32(0, 0xFFFF), _obj(t), t.buf(0x14), t.buf(4), t.u32(0, 9)]
