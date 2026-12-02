"""tests for match/src/quad_arm.c (tools/difftest.py; match/GUIDE.md says how they are written). A four-armed object's
work (0xA8 bytes, its task header before it): its place, its angle about X, its two matrices and its nodes. Shallow: the
nj matrix calls and the model draws are noted with their arguments (the matrices, the nodes and the work by value)."""
import struct

SIGS = {
    'njPushMatrixEx': '', 'njPopMatrixEx': '', 'njTranslateEx': 'p', 'njRotateY': 'pi', 'njRotateX': 'pi',
    'njSetMatrix': 'pp', 'model_draw_nodes': 'iippp', 'model_draw': 'ii',
}


def quad_arm_draw(t):
    """one draw: the work's place, angle and matrices random, its nodes a random address; the arms' flags are the
    same for every call (the place lists are the game's)"""
    t.shallow = True
    t.ret = None
    h = bytearray(0x18)
    w = bytearray(t.rng.getrandbits(8) for _ in range(0xA8))
    struct.pack_into('<3f', w, 0, t.rng.uniform(-30, 30), t.rng.uniform(-40, 40), t.rng.uniform(-2, 2))
    struct.pack_into('<i', w, 0x18, t.rng.randrange(0x10000))
    struct.pack_into('<I', w, 0xA4, t.rng.randrange(0x8C000000, 0x8CFFFFFF) & ~3)
    return [t.bytes(bytes(h) + bytes(w)) + 0x18]
