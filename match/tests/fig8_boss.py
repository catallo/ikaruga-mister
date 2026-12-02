"""tests for match/src/fig8_boss.c (tools/difftest.py; match/GUIDE.md says how they are written). The controller's work
(0x4608 bytes, its task header before it): its model nodes at +0x604. Shallow: model_nodes_close and 8C0CBFF0 are noted."""
import struct

SIGS = {'model_nodes_close': 'p', 'FUN_8c0cbff0': '', 'njSin': 'i>f', 'njCos': 'i>f',
        'fig8_fan_make': 'ppcc', 'fig8_spark_make': 'pcb12iff'}


def fig8_end(t):
    """the end: the nodes noted (any address, the same in both runs), then the rest of the end"""
    t.shallow = True
    t.ret = None
    hdr = bytes(0x18)
    w = bytearray(t.rng.getrandbits(8) for _ in range(0x4608))
    struct.pack_into('<I', w, 0x604, t.rng.randrange(0x8C000000, 0x8CFFFFFF) & ~3)
    return [t.bytes(hdr + bytes(w)) + 0x18]


def fig8_step(t):
    """the step: each state, the wait's end, the fires of both sides (done or not), the fans at frame 0x180"""
    t.shallow = True
    t.ret = None
    hdr = bytes(0x18)
    w = bytearray(t.rng.getrandbits(8) for _ in range(0x4608))
    r = t.rng
    struct.pack_into('<f', w, 0x12C, r.choice([0.5, 2.4, 2.4999, 2.5, 3.0]) * (1 + r.random() * 0.01))
    struct.pack_into('<f', w, 0x14, r.uniform(-30, 30))
    struct.pack_into('<f', w, 0x18, r.uniform(-30, 30))
    struct.pack_into('<i', w, 0x10, r.getrandbits(16))
    w[0x01] = r.choice([0, 1, 1, 1, 2, 2, 2, 3])
    w[0x04] = r.choice([0, 1, 1])
    struct.pack_into('<H', w, 0x0C, r.choice([0, 59, 60, 60, 61, 0x17F, 0x180, 0x180, 7]))
    gap = r.choice([0, 1, 2, 3])
    struct.pack_into('<H', w, 0x15C, gap)
    struct.pack_into('<H', w, 0x15A, r.choice([gap, gap, gap, 0, 1]))
    w[0x158] = r.choice([0, 1])
    w[0x13C] = r.choice([0, 0, 1])
    w[0x13D] = r.choice([0, 0, 1])
    for k in range(6):
        struct.pack_into('<f', w, 0x140 + 4 * k, r.uniform(-30, 30))
    struct.pack_into('<H', w, 0x3C4, r.getrandbits(16))
    struct.pack_into('<H', w, 0x404, r.getrandbits(16))
    return [t.bytes(hdr + bytes(w)) + 0x18]
