"""tests for match/src/six_part.c (tools/difftest.py; match/GUIDE.md says how they are written). The make runs task_create
as the game's (deep): its work (0x34 bytes, junk before the make) is zeroed as the game does. The draw is shallow: its
matrix calls and its six models are noted; the body's turns, the angle and the side place are random."""
import struct

SIGS = {'njPushMatrixEx': '', 'njPopMatrixEx': '', 'njTranslate': 'ifff', 'njRotateX': 'ii', 'njRotateY': 'ii',
        'njRotateZ': 'ii', 'model_draw': 'ii'}


def six_part_make(t):
    """the make: its task (0x34 bytes of junk before the make, zeroed in it), list 0"""
    t.ret = None
    return []


def six_part_draw(t):
    """the draw, shallow: the body's turns, the angle (one way, then the other) and the side place (either sign) vary"""
    t.shallow = True
    t.ret = None
    r = t.rng
    w = bytearray(r.getrandbits(8) for _ in range(0x34))
    struct.pack_into('<3i', w, 0x0C, r.randrange(-0x4000, 0x4000), r.randrange(0x10000), r.randrange(-0x8000, 0x8000))
    struct.pack_into('<i', w, 0x28, r.randrange(-0x4000, 0x4000))
    struct.pack_into('<f', w, 0x30, r.choice([-1, 1]) * r.uniform(0, 30))
    return [t.bytes(bytes(0x18) + bytes(w)) + 0x18]
