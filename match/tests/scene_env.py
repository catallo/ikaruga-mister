"""tests for match/src/scene_env.c (tools/difftest.py; match/GUIDE.md says how they are written). The light and fog
are written by init; make, draw, update and end are shallow (the strips, the model and the camera need the game's
data, which a test does not build): their callees are noted with their arguments."""
import struct

from common import ARENA

DAT_8C1E3CEC = 0x8C1E3CEC
SIGS = {
    'scene_env_init': '', 'task_create': 'ppii>p', 'cnk_strips_open': 'p>p', 'cnk_strips_close': 'p',
    'cnk_strips_scroll': 'phh', 'motion_step': 'ciipf>i', 'njPushMatrixEx': '', 'njPopMatrixEx': '',
    'njUnitMatrix': 'i', 'njSetCamera': 'p', 'model_draw_motion': 'fiii>i', 'fog_color': 'ccc', 'fog_fade_set': 'f',
}


def scene_env_init(t):
    """the light and the fog: the colours, ambient levels, the fog's colour and fade, fog_mode 1 and on"""
    t.shallow = True
    t.ret = None
    return []


def scene_env_make(t):
    """the make: the init (noted), the task made, its model's strips from the bank entry, the end set"""
    t.shallow = True
    t.ret = None
    b = t.bytes(bytes(0x40))                       # the bank entry: +0x1C points to the model's holder
    a = t.bytes(bytes(0x40))                       # the holder: +0x2C points to the model
    struct.pack_into('<I', t.mem, a - ARENA + 0x1C, b)
    struct.pack_into('<I', t.mem, b - ARENA + 0x2C, t.rng.randrange(0x8C000000, 0x8CFFFFFF) & ~3)
    t.poke32(DAT_8C1E3CEC, a)
    return []


def scene_env_draw(t):
    """the draw: the camera, the two parts at the frame"""
    t.shallow = True
    t.ret = None
    w = bytearray(0xC)
    struct.pack_into('<f', w, 4, t.rng.uniform(-50, 50))
    struct.pack_into('<I', w, 8, t.rng.randrange(0x8C000000, 0x8CFFFFFF) & ~3)
    return [t.bytes(bytes(0x18) + bytes(w)) + 0x18]


def scene_env_update(t):
    """the update: the strips scroll, the frame steps"""
    t.shallow = True
    t.ret = None
    w = bytearray(0xC)
    struct.pack_into('<f', w, 4, t.rng.uniform(-50, 50))
    struct.pack_into('<I', w, 8, t.rng.randrange(0x8C000000, 0x8CFFFFFF) & ~3)
    return [t.bytes(bytes(0x18) + bytes(w)) + 0x18]


def scene_env_end(t):
    """the end: the strips closed"""
    t.shallow = True
    t.ret = None
    w = bytearray(0xC)
    struct.pack_into('<I', w, 8, t.rng.randrange(0x8C000000, 0x8CFFFFFF) & ~3)
    return [t.bytes(bytes(0x18) + bytes(w)) + 0x18]
