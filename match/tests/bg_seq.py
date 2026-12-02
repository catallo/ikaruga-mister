"""tests for match/src/bg_seq.c (tools/difftest.py; match/GUIDE.md says how they are written)"""
import struct

from model import _Calls

CAM = 0x8C1E7E90
STAGE_POS = 0x8C1E7D64
BANK_PTR = 0x8C1E3D6C
TASK_CREATE = 0x8C079314
CNK_STRIPS_OPEN = 0x8C07A8B0
SIGS = {
    'task_end': 'p', 'tween_int_start': 'ippii', 'FUN_8c09dc38': '', 'sweep_bar_create': '', 'players_dec_26': '',
    'cnk_strips_scroll': 'pii', 'njPushMatrixEx': '', 'njPopMatrixEx': '', 'njTranslate': 'pfff', 'njRotateY': 'pi',
    'njRotateX': 'pi', 'model_draw': 'ii', 'cnk_strips_open': 'p>p', 'task_create': 'ppii>p',
    'FUN_8c09d4f4': '', 'bg_seq_create': '', 'cnk_strips_close': 'p',
}

UNREACHED = {'bg_seq_update': 'the switch is on a byte the game zero-extends (extu.b) before a test for a negative value (8C09D96C-8C09D972), so the negative path never holds'}


def _work(t, state, timer, x, rot_x, rot_y):
    """a background sequence's work (0x20 bytes) with its task header before it: returns the work"""
    b = bytearray(t.rng.randrange(256) for _ in range(0x20))
    b[0] = state
    b[1] = t.rng.choice((0, 2, 3))
    struct.pack_into('<H', b, 8, timer)
    struct.pack_into('<f', b, 0xC, x)
    struct.pack_into('<2i', b, 0x10, rot_x, rot_y)
    struct.pack_into('<2I', b, 0x18, t.buf(0x40), t.buf(0x40) if t.u32(0, 1) else 0)
    return t.bytes(bytes(0x18) + bytes(b)) + 0x18


def bg_seq_update(t):
    t.shallow = True
    t.ret = None
    t.pokef(STAGE_POS, t.rng.choice((2000.0, 2300.0, 2300.5, 2600.0, 2700.0, 2701.0, 3000.0, 7000.0)))
    state = t.rng.choice((0, 1, 2, 3, 4, 5, 2, 3, 4, 6, 200))
    timer = t.rng.choice((0, 1, 54, 55, 479, 480, 800, 801, 900, 901, t.u32(0, 1000)))
    x = t.rng.choice((-2000.0, -1500.5, -1499.0, -1501.0, 0.0, t.rng.uniform(-2500, 500)))
    return [_work(t, state, timer, x, t.u32(-6144, 0), t.u32(-20000, 20000))]


def bg_seq_draw(t):
    t.shallow = True
    t.ret = None
    cam = bytearray(0xA0)
    struct.pack_into('<3f', cam, 0x20, t.rng.uniform(-100, 100), t.rng.uniform(-100, 100), t.rng.uniform(-100, 100))
    t.poke32(CAM, t.bytes(bytes(cam)))
    return [_work(t, t.u32(0, 5), 0, t.rng.uniform(-2500, 500), t.u32(-6144, 0), t.u32(-20000, 20000))]


def bg_seq_end(t):
    t.shallow = True
    t.ret = None
    return [_work(t, 5, 0, 0.0, 0, 0)]


def bg_seq_create(t):
    t.ret = None
    c = _Calls(t)
    bank = t.bytes(bytes(t.rng.randrange(256) for _ in range(0x40)))
    t.poke32(BANK_PTR, bank)
    work = t.bytes(bytes(0x18 + 0x20)) + 0x18
    c.replace(TASK_CREATE, 'ppii>p', ret=work if t.u32(0, 3) else 0, tag=1)
    c.replace(CNK_STRIPS_OPEN, 'p>p', ret=t.buf(0x40), tag=2)
    return []


def bg_seq_start(t):
    t.shallow = True
    t.ret = None
    return []
