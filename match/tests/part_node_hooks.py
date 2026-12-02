"""tests for match/src/part_node_hooks.c (tools/difftest.py; match/GUIDE.md says how they are written). Each hook gets
its owner's work (a stage 4 part or the boss core, 0x380 bytes of junk with its task header before it). njGetMatrix
and njTranslate are noted with their arguments (shallow): the matrix stack is the game's own and not needed here."""
import struct

SIGS = {'njGetMatrix': 'p', 'njTranslate': 'pfff'}


def _owner(t, **floats):
    """the owner's work: junk with its floats (by offset) set; returns its address"""
    w = bytearray(t.rng.getrandbits(8) for _ in range(0x380))
    for off, v in floats.items():
        struct.pack_into('<f', w, int(off[1:], 16), v)
    t.bytes(bytes(0x18))
    return t.bytes(bytes(w))


def _hook(t, **floats):
    t.shallow = True
    t.ret = None
    return [_owner(t, **floats)]


def stage4_part_hook_mat_2f4(t):
    return _hook(t)


def stage4_part_hook_mat_334(t):
    return _hook(t)


def boss_core_hook_mat_0f4(t):
    return _hook(t)


def boss_core_hook_mat_134(t):
    return _hook(t)


def boss_core_hook_mat_174(t):
    return _hook(t)


def boss_core_hook_mat_1b4(t):
    return _hook(t)


def boss_core_hook_mat_1f4(t):
    return _hook(t)


def boss_core_hook_mat_234(t):
    return _hook(t)


def boss_core_hook_mat_274(t):
    return _hook(t)


def boss_core_hook_mat_2b4(t):
    return _hook(t)


def boss_core_hook_translate_y(t):
    return _hook(t, x378=t.rng.uniform(-60, 60))


def boss_core_hook_translate_z(t):
    return _hook(t, x37c=t.rng.uniform(-60, 60))


def boss_core_hook_translate_neg_z(t):
    return _hook(t, x37c=t.rng.uniform(-60, 60))
