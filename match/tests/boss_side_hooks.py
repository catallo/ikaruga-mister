"""tests for match/src/boss_side_hooks.c (tools/difftest.py; match/GUIDE.md says how they are written). The before
routine that does nothing runs as it is. The turn calls njRotateY with no matrix: the call is noted (shallow). The end
clears DAT_8c200df8 (poked to a value first, so the store shows) and calls model_nodes_close, noted with its nodes."""
from common import ARENA

DAT_SIDE = 0x8C200DF8                   # DAT_8c200df8: the boss side in use
SIGS = {'njRotateY': 'ii', 'model_nodes_close': 'p'}


def boss_side_before_none(t):
    t.ret = None
    return [t.buf(0x100)]


def boss_side_turn_before(t):
    t.shallow = True
    t.ret = None
    return [t.buf(0x100)]


def boss_side_end(t):
    t.shallow = True
    t.ret = None
    t.poke32(DAT_SIDE, t.rng.randrange(1, 1 << 32))
    w = t.buf(0x100)
    nodes = t.buf(0x80)
    struct_pos = w - ARENA + 0x78
    t.mem[struct_pos:struct_pos + 4] = nodes.to_bytes(4, 'little')
    return [w]
