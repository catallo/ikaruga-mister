"""tests for match/src/boss_core.c (tools/difftest.py; match/GUIDE.md says how they are written). The core's work
(0x380 bytes: its state at +0x1C, its count at +0x28) is built here; the stage's flags (stage_state_q's byte 6, at
0x8C1E7D50) are poked; the task calls are recorders (_Calls) that note their arguments."""
import struct

from model import _Calls

FLAG_6 = 0x8C1E7D50                                            # stage_state_q's flags byte 6 (+0x2C)
TASK_CREATE = 0x8C079314
TASK_END = 0x8C079474
SIGS = {'task_create': 'ppii>p', 'task_end': 'p', 'model_nodes_open': 'i>p'}
_CALLS = [0]


def _next():
    """which of the 25 calls this is"""
    _CALLS[0] += 1
    return _CALLS[0] % 25


def _core(t, state, count):
    """a boss core's work (0x380 bytes), its state and count set; returns its address"""
    b = bytearray(t.rng.getrandbits(8) for _ in range(0x380))
    struct.pack_into('<B', b, 0x1C, state)
    struct.pack_into('<B', b, 0x28, count)
    return t.bytes(bytes(b))


# -- boss_count_update ------------------------------------------------------------------------------------------
def boss_count_update(t):
    t.ret = None
    k = _next() - 1
    _Calls(t).replace(TASK_END, 'p')
    t.poke8(FLAG_6, (t.u32(0, 255) & ~4) | (0x04 if k % 3 != 1 else 0))     # other bits of the byte junk; bit 2 the flag
    state = (12, 11, 0, 5, 13, 1, 7)[k % 7]
    count = (0, 3, 4, 2)[k % 4]
    core = _core(t, state, count)
    return [t.bytes(struct.pack('<I', core))]


# -- boss_count_make --------------------------------------------------------------------------------------------
def boss_count_make(t):
    t.ret = None
    k = _next() - 1
    arm = t.buf(4)
    c = _Calls(t)
    c.replace(TASK_CREATE, 'ppii>p', ret=0 if k % 5 == 4 else arm)
    return [_core(t, k % 12, k % 5)]


# -- boss_core_make ---------------------------------------------------------------------------------------------
MODEL_NODES_OPEN = 0x8C07AC60
FUN_8C0BB3EC, FUN_8C0BE04C = 0x8C0BB3EC, 0x8C0BE04C


def boss_core_make(t):
    t.ret = None
    k = _next() - 1
    base = t.buf(0x18 + 0x380)                                 # the task header (end at +0xC), then the work
    arm = base + 0x18
    nodes = t.buf(0x340)                                       # the model's nodes: the hooks are written here
    c = _Calls(t)
    c.replace(TASK_CREATE, 'ppii>p', ret=0 if k % 5 == 4 else arm)
    c.replace(MODEL_NODES_OPEN, 'i>p', ret=nodes)
    c.replace(FUN_8C0BB3EC, 'p')
    c.replace(FUN_8C0BE04C, 'p')
    return []
