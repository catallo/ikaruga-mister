"""tests for match/src/lamp.c (tools/difftest.py; match/GUIDE.md says how they are written). A lamp's work is built here
(its place, depth, team, sprite and angle); the camera's distance is poked; the sprite and the matrix calls are shallow
(noted, not run); the hit list is noted (hit_list_add, side 4)."""
import struct

from common import ARENA

CAM = 0x8C1E7E90
G_FRAME = 0x8C174E00                                           # g_frame: the flicker's sign by its bit 0
SIGS = {
    'njPushMatrixEx': '', 'njPopMatrixEx': '', 'njTranslate': 'ifff', 'sprite_draw_here_z': 'fiipi',
    'hit_list_add': 'ip',
}
_CALLS = [0]


def _next():
    """which of the 25 calls this is"""
    _CALLS[0] += 1
    return _CALLS[0] % 25


def lamp_draw(t):
    t.ret = None
    t.shallow = True
    k = _next() - 1
    t.poke32(G_FRAME, (k // 2) & 0xFFFFFFFF)                    # both bits of the frame, for both teams
    cam = t.bytes(bytes(0x20))
    t.poke32(cam + 8, t.rng.randint(-500, 500) & 0xFFFFFFFF)
    t.poke32(CAM, cam)
    hdr = bytearray(0x18)
    addr = t.bytes(bytes(hdr))
    b = bytearray(t.rng.getrandbits(8) for _ in range(0x7C))
    struct.pack_into('<3f', b, 0x00, t.rng.uniform(-30, 30), t.rng.uniform(-30, 30), t.rng.uniform(-30, 30))
    struct.pack_into('<f', b, 0x0C, t.rng.uniform(-5, 5))
    struct.pack_into('<B', b, 0x22, k % 2)                        # the hit object's team: its side's bit
    struct.pack_into('<B', b, 0x60, k % 4)                        # the index added to the sprite
    struct.pack_into('<i', b, 0x64, t.rng.randint(-0x8000, 0x7FFF))
    struct.pack_into('<i', b, 0x68, 0x10000 | (k % 3) << 8 | 4)   # bank, set and sprite
    struct.pack_into('<I', b, 0x6C, t.rng.getrandbits(32))
    struct.pack_into('<I', b, 0x70, t.buf(8))
    t.bytes(bytes(b))
    return [addr + 0x18]
