"""tests for match/src/boss1_node.c (tools/difftest.py; match/GUIDE.md says how they are written)"""
import struct

SIGS = {'njGetMatrix': 'p', 'njPushMatrixEx': '', 'njPopMatrixEx': '', 'njScale': 'pfff', 'njTranslate': 'pfff',
        'njSetMatrix': 'pp', 'obj_model_draw': 'iip'}


def _boss(t, **flags):
    """the boss's work (0x2D0 bytes of junk) with some flag bytes set or clear"""
    b = bytearray(t.rng.getrandbits(8) for _ in range(0x2D0))
    for off, v in flags.items():
        b[int(off[1:], 16)] = v
    return t.bytes(bytes(b))


def _flag(t):
    return t.rng.choice((0, 1, 1, 0x80, t.u32(0, 255)))


def boss1_node_save_arm(t):
    t.shallow = True
    t.ret = None
    return [_boss(t)]


def boss1_node_save_core(t):
    t.shallow = True
    t.ret = None
    return [_boss(t, xff=_flag(t))]


def boss1_node_hide_arm(t):
    t.shallow = True
    t.ret = None
    return [_boss(t, xad=_flag(t))]


def boss1_node_hide_core(t):
    t.shallow = True
    t.ret = None
    return [_boss(t, xfe=_flag(t), xff=_flag(t))]


def boss1_draw_arm(t):
    t.shallow = True
    t.ret = None
    return [_boss(t, xad=_flag(t))]
