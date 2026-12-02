"""tests for match/src/pair_obj.c (tools/difftest.py; match/GUIDE.md says how they are written)"""
import struct

from common import ARENA
from model import _Calls

STAGE_POS = 0x8C1E7D64           # stage_state_q +0x40 (stage_pos)
TASK_CREATE = 0x8C079314
PART_MAKE = 0x8C093C3C
MODEL_NODES_OPEN = 0x8C07AC60
RING_PART_INIT, RING_PART_START = 0x8C096944, 0x8C097168

SIGS = {
    'stage_bar_set': 'p', 'njPushMatrixEx': '', 'njPopMatrixEx': '', 'njTranslate': 'pfff', 'njRotateZ': 'pi',
    'njCalcPointEx': 'pp', 'aim_turn_to': 'ipii>i', 'snd_midi_stop': 'c', 'snd_shot_stop': 'c',
    'kill_fx_b': 'ipppfi', 'snd_shot_play': 'pi', 'task_end': 'p', 'FUN_8c09744c': 'b64>p', 'snd_shot_move': 'cp',
    'motion_step': 'iiipf', 'task_create': 'ppii>p', 'part_make': 'ppipp', 'model_nodes_open': 'i>p',
    'rand16': '>i', 'ring_part_init': 'p', 'ring_part_start': 'p', 'model_nodes_close': 'p',
}


def _fake(t, dying):
    """another task's work (the parent or the controller): its task header (dying at +1), then 0x80 bytes"""
    h = bytearray(0x18)
    h[1] = dying
    w = bytes(t.rng.getrandbits(8) for _ in range(0x80))
    return t.bytes(bytes(h) + w) + 0x18


def big_end(t):
    """the object's end: model_nodes_close of its nodes (+0x1C4)"""
    t.shallow = True
    t.ret = None
    o = t.buf(0x1C8)
    t.poke32(o + 0x1C4, t.rng.randint(0x1000, 0xFFFFFF) & ~3)
    return [o]


# (hp, parent, owner, count, state): parent and owner are None (a null pointer) or the task's dying byte; a case
# for each of the routine's paths: dead with and without a parent and a controller, the controller's count going
# down, the new object made (count 0, before 1850), alive in each state with and without a parent (the aim), the
# parent or controller dying
_CASES = (
    (0, None, None, 1, 0),  # dead: nothing to tell
    (0, 0, None, 1, 1),     # dead: the parent is told
    (0, None, 1, 0, 2),     # dead: the controller is dying, so it is cleared (nothing made)
    (0, None, 0, 0, 0),     # dead: the controller's count down to 0 (a new one made, before 1850)
    (0, None, 0, 1, 1),     # dead: the controller's count down, none made
    (0, 1, None, 0, 2),     # dead: the parent is dying, so cleared; the controller is not there
    (1, None, None, 0, 0),  # alive: no parent: it turns toward the ship
    (1, 1, None, 0, 1),     # alive: the parent is dying, so cleared: it turns
    (1, 0, None, 0, 2),     # alive: the parent is not dying: it does not turn
    (1, None, 1, 0, 1),     # alive: the controller is dying, so cleared
)


def big_update(t):
    """one update of a big object (its work 0x1C8, with the task header before it): the callees are noted"""
    t.shallow = True
    t.ret = None
    hp, parent, owner, count, state = t.rng.choice(_CASES)
    t.pokef(STAGE_POS, t.rng.choice((1000.0, 1849.5, 1850.0, 2000.0)))
    f = t.rng.uniform
    b = bytearray(0x1C8)
    struct.pack_into('<3f', b, 4, f(-30, 30), f(-40, 40), f(-3, 3))
    struct.pack_into('<2f', b, 0x10, f(-1, 1), f(-1, 1))
    struct.pack_into('<3i', b, 0x1C, t.rng.randint(-0x8000, 0x8000), t.rng.randint(0, 0xFFFF),
                     t.rng.randint(0, 0xFFFF))
    struct.pack_into('<H', b, 0x30, hp)
    b[0x68] = state
    b[0x6C] = count
    b[0x6D] = t.rng.choice((0xFF, 3))
    b[0x6E] = t.rng.choice((0xFF, 2))
    struct.pack_into('<i', b, 0x78, t.rng.randint(0, 0xFFFF))
    b[0x80:0xC0] = bytes(t.rng.getrandbits(8) for _ in range(0x40))
    b[0xBE] = count
    b[0xBF] = t.rng.choice((0, 1))
    struct.pack_into('<f', b, 0xC4, f(0, 5))
    struct.pack_into('<57f', b, 0xC8, *(f(-30, 30) for _ in range(57)))
    struct.pack_into('<f', b, 0x1B0, f(-2, 2))
    struct.pack_into('<i', b, 0x1B4, t.rng.randint(0, 0xFFFF))
    struct.pack_into('<I', b, 0x1B8, t.rng.choice((0x8C096944, 0x8C097168)))     # ring_part_init, ring_part_start
    if parent is not None:
        struct.pack_into('<I', b, 0x1BC, _fake(t, parent))
    if owner is not None:
        struct.pack_into('<I', b, 0x1C0, _fake(t, owner))
    return [t.bytes(bytes(0x18) + bytes(b)) + 0x18]


def big_make(t):
    """a new big object from a 0x40-byte spec. Deep, except that its callees are recorders: task_create (its work
    made here, with the state the test chooses, or no memory), part_make, model_nodes_open and the table's two
    routines (ring_part_init, ring_part_start). A shallow test would not run recorders, so it is deep here"""
    t.ret = 'r0'
    spec = bytearray(t.rng.getrandbits(8) for _ in range(0x40))
    spec[0x3F] = t.rng.choice((0, 1))
    spec[0x3E] = t.rng.choice((0, 1, 2))
    sp = t.bytes(bytes(spec))
    c = _Calls(t)
    if t.rng.random() < 0.25:
        c.replace(TASK_CREATE, 'ppii', ret=0, tag=1)           # no memory: nothing made
    else:
        w = bytearray(0x400)
        w[0x68] = t.rng.choice((0, 1, 2))
        c.replace(TASK_CREATE, 'ppii', ret=t.bytes(bytes(0x18) + bytes(w)) + 0x18, tag=1)
    c.replace(PART_MAKE, 'ppipp', tag=2)
    c.replace(MODEL_NODES_OPEN, 'i', ret=t.bytes(bytes(0x100)), tag=3)
    c.replace(RING_PART_INIT, 'p', tag=4)
    c.replace(RING_PART_START, 'p', tag=5)
    return [sp]
