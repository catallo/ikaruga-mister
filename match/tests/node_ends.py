"""tests for match/src/node_ends.c (tools/difftest.py; match/GUIDE.md says how they are written). Each end is handed
its work (the node tree's pointer at its offset is a model's tree, closed by model_nodes_close: shallow, so the
call is noted with its argument)."""
import struct

SIGS = {'model_nodes_close': 'p'}


def _work(t, size, off):
    """a work of size bytes of junk with a node tree pointer at off (a block of 0x40 bytes made for it)"""
    w = bytearray(t.rng.getrandbits(8) for _ in range(size))
    struct.pack_into('<I', w, off, t.bytes(bytes(0x40)))
    return t.bytes(bytes(w))


def _end(t, size, off):
    t.shallow = True
    t.ret = None
    return [_work(t, size, off)]


def boss_core_end(t):
    return _end(t, 0x380, 0x38)


def stage4_gun_end(t):
    return _end(t, 0x8C, 0x6C)


def stage4_pod_end(t):
    return _end(t, 0x80, 0x6C)


def stage4_arm_end(t):
    return _end(t, 0x80, 0x6C)


def big_boss_end(t):
    return _end(t, 0x6C4, 0x678)
