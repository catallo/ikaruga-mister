"""tests for match/src/layers.c (tools/difftest.py; match/GUIDE.md says how they are written)"""
import struct

from common import ARENA
from model import _Calls

STAGE_POS = 0x8C1E7D64
STAGE_STATE = 0x8C1E7D24
G_FRAME_RUN = 0x8C174E04
BANK_OBJ = 0x8C1E3DAC
BANK_OBJ2 = 0x8C1E3E6C
CAM = 0x8C1E7E90
HORIZON_TURN = 0x8C1E7E54
TASK_CREATE = 0x8C079314
CNK_STRIPS_OPEN = 0x8C07A8B0
SIGS = {
    'obj_draw_parts': 'pi', 'cnk_strips_scroll': 'phh', 'cnk_strips_close': 'p', 'task_end': 'p',
    'strips3_start': '', 'strip_start': '', 'tiles_start': '', 'model_draw': 'ii', 'njTranslate': 'pfff',
    'njPushMatrixEx': '', 'njPopMatrixEx': '', 'njRotateZ': 'pi', 'njSin': 'i>f', '__l_divs': 'ii>i',
}


def _header_work(t, n, fields=()):
    """a work of n bytes (fields: offset, format, values) with its 0x18-byte task header before it"""
    b = bytearray(t.rng.randrange(256) for _ in range(n))
    for off, fmt, vals in fields:
        struct.pack_into(fmt, b, off, *vals)
    return t.bytes(bytes(0x18) + bytes(b)) + 0x18


def _object_chain(t, keys):
    """a bank's object chain: the object at +0x30 of a block (returns the block); the objects are linked by child
    (+0x2C, the first) and next (+0x30); each has its key at +4"""
    n = len(keys)
    block = t.bytes(bytes(0x40 + 0x34 * n))
    objs = [block + 0x40 + 0x34 * i for i in range(n)]
    for i, o in enumerate(objs):
        struct.pack_into('<I', t.mem, o - ARENA + 4, keys[i])
        struct.pack_into('<I', t.mem, o - ARENA + 0x30, objs[i + 1] if i + 1 < n else 0)
    struct.pack_into('<I', t.mem, objs[0] - ARENA + 0x2C, objs[1])
    struct.pack_into('<I', t.mem, block - ARENA + 0x30, objs[0])
    return block


def strips3_draw(t):
    t.shallow = True
    t.ret = None
    return [_header_work(t, 0xC)]


def strips3_update(t):
    t.shallow = True
    t.ret = None
    t.poke32(G_FRAME_RUN, t.u32(0, 3))
    t.pokef(STAGE_POS, t.rng.choice((2000.0, 2500.0, 2500.5, 2600.0, 3000.0)))
    return [_header_work(t, 0xC, ((0, '<3I', (t.buf(0x40), t.buf(0x40), t.buf(0x40))),))]


def strips3_end(t):
    t.shallow = True
    t.ret = None
    return [_header_work(t, 0xC, ((0, '<3I', (t.buf(0x40), t.buf(0x40), t.buf(0x40))),))]


def strips3_start(t):
    t.ret = None
    c = _Calls(t)
    k = t.u32(0, 1000)
    t.poke32(BANK_OBJ, _object_chain(t, (k, k, k, k + 1, k + 2)))
    work = t.bytes(bytes(0x18 + 0xC)) + 0x18
    c.replace(TASK_CREATE, 'ppii>p', ret=work if t.u32(0, 3) else 0, tag=1)
    c.replace(CNK_STRIPS_OPEN, 'p>p', ret=t.buf(0x40), tag=2)
    return []


def strips3_start_thunk(t):
    t.shallow = True
    t.ret = None
    return []


def strip_draw(t):
    t.shallow = True
    t.ret = None
    return [_header_work(t, 8)]


def strip_update(t):
    t.shallow = True
    t.ret = None
    t.pokef(STAGE_POS, t.rng.choice((2900.0, 2950.0, 2950.5, 3100.0)))
    return [_header_work(t, 8, ((4, '<I', (t.buf(0x40),)),))]


def strip_end(t):
    t.shallow = True
    t.ret = None
    return [_header_work(t, 8, ((4, '<I', (t.buf(0x40),)),))]


def strip_start(t):
    t.ret = None
    c = _Calls(t)
    obj = t.buf(0x40)
    block = t.bytes(bytes(0x40))
    struct.pack_into('<I', t.mem, block - ARENA + 8, obj)
    t.poke32(BANK_OBJ2, block)
    work = t.bytes(bytes(0x18 + 8)) + 0x18
    c.replace(TASK_CREATE, 'ppii>p', ret=work if t.u32(0, 3) else 0, tag=1)
    c.replace(CNK_STRIPS_OPEN, 'p>p', ret=t.buf(0x40), tag=2)
    return []


def tiles_draw(t):
    t.shallow = True
    t.ret = None
    t.pokef(STAGE_POS, t.rng.choice((1000.0, 6750.0, 6750.5, 7000.0)))
    t.pokef(STAGE_STATE + 0x15C, t.rng.uniform(-5000.0, 5000.0))
    return [_header_work(t, 4)]


def tiles_update(t):
    t.shallow = True
    t.ret = None
    t.pokef(STAGE_POS, t.rng.choice((7000.0, 7500.0, 7500.5, 8000.0)))
    return [_header_work(t, 4)]


def tiles_start(t):
    t.ret = None
    _Calls(t).replace(TASK_CREATE, 'ppii>p', ret=0, tag=1)
    return []


def layers_start(t):
    t.shallow = True
    t.ret = None
    return []


def horizon_draw(t):
    t.shallow = True
    t.ret = None
    cam = bytearray(0x80)
    struct.pack_into('<3f', cam, 0x20, t.rng.uniform(-100, 100), t.rng.uniform(-100, 100), t.rng.uniform(-100, 100))
    t.poke32(CAM, t.bytes(bytes(cam)))
    t.poke32(HORIZON_TURN, t.rng.choice((0, 0x1800, 0x1801, -0x1801, -0x1800, 5000, -9000, 0x2000)) & 0xFFFFFFFF)
    return [_header_work(t, 0x10, ((4, '<i', (t.u32(-0x8000, 0x8000),)), (0xC, '<f', (t.rng.uniform(-400, 400),))))]
