"""tests for match/src/boss2_make.c (tools/difftest.py; match/GUIDE.md says how they are written). Its callees are
recorders (_Calls): task_create gives the work (or 0), model_nodes_open gives a node tree by its model's number (a
few instructions: five different trees, so each node's routine lands in its own), obj_init and obj_make fill the
hit object's first word with junk (the maker ORs bit 1 into it), and the two side pieces' maker is noted."""
import struct

from model import _Calls

TASK_CREATE, MODEL_NODES_OPEN, OBJ_INIT, OBJ_MAKE, ARM_CREATE = 0x8C079314, 0x8C07AC60, 0x8C08A394, 0x8C08A3E8, 0x8C0A5248
STAGE_FLAG, DIFFICULTY = 0x8C1E7D24 + 0x18, 0x8C174E18
SIGS = {'task_create': 'ppii>p', 'model_nodes_open': 'i>p', 'obj_init': 'pchhpp', 'obj_make': 'ppchhpp',
        'boss2_arm_create': 'pi'}
_CALLS = [0]


def _next():
    """which of the 25 calls this is (0 to 24)"""
    _CALLS[0] += 1
    return (_CALLS[0] - 1) % 25


def boss2_make(t):
    t.ret = None
    k = _next()
    work = t.bytes(bytes(t.rng.getrandbits(8) for _ in range(0x18 + 0x7A8))) + 0x18
    trees = t.bytes(bytes(t.rng.getrandbits(8) for _ in range(0x800)))
    c = _Calls(t)
    c.replace(TASK_CREATE, 'ppii>p', 0 if k % 8 == 7 else work, 1)
    # model_nodes_open: tree number (id & 7: 0, 4, 5, 6, 7) times 0x100 from trees
    code = t.bytes(struct.pack('<6H', 0x6043, 0xC907, 0x4018, 0xD101, 0x000B, 0x301C) + struct.pack('<I', trees))
    assert code % 4 == 0
    for i, x in enumerate(struct.pack('<3H', 0xD001, 0x402B, 0x0009) + b'\x09\x00' + struct.pack('<I', code)):
        t.poke8(MODEL_NODES_OPEN + i, x)
    c.replace(OBJ_INIT, 'pchhpp', 0, 2, put=[(0, [t.rng.getrandbits(32)])])
    c.replace(OBJ_MAKE, 'ppchhpp', 0, 3, put=[(1, [t.rng.getrandbits(32)])])
    c.replace(ARM_CREATE, 'pi', 0, 4)
    t.poke8(STAGE_FLAG, k % 2)
    t.poke8(DIFFICULTY, (k // 2) % 3)
    return []
