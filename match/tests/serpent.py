"""tests for match/src/serpent.c (tools/difftest.py; match/GUIDE.md says how they are written)"""
import struct

from model import _Calls

STAGE = 0x8C1E7D24                  # stage_state_q
STAGE_POS = STAGE + 0x40
TASK_CREATE = 0x8C079314
KILL_FX_B, STAGE_BAR_SET, SND_SHOT_PLAY, MOTION_STEP = 0x8C090568, 0x8C08FF98, 0x8C07E1B0, 0x8C07CC64
NJ_PUSH, NJ_POP, NJ_TRANSLATE_EX, NJ_ROTATE_Y, NJ_TRANSLATE, NJ_GET_TRANSLATION = (
    0x8C05A460, 0x8C05A2DC, 0x8C05D1F4, 0x8C05AA34, 0x8C05D18C, 0x8C0577A8)
OBJ_MAKE, NODES_OPEN, NODES_CLOSE, PART_MAKE = 0x8C08A3E8, 0x8C07AC60, 0x8C07ACD8, 0x8C097F84

UNREACHED = {'serpent_update': 'the switch on the state byte tests it for below 0 (8C09872A): the byte is read unsigned, so it never is'}

SIGS = {'task_create': 'ppii>p', 'task_end': 'p', 'kill_fx_b': 'ippfi', 'bullet_create': 'ippiifff>p',
        'stage_bar_set': 'p', 'snd_shot_play': 'pi', 'motion_step': 'iiipf>i', 'obj_make': 'ppiiipp',
        'FUN_8c097f84': 'pipip', 'boss_path_point': 'fp', 'model_nodes_open': 'i>p', 'model_nodes_close': 'p'}


def _f(x):
    return struct.unpack('<I', struct.pack('<f', x))[0]


def _work(t, n, fields=()):
    """a task's work: its 0x18-byte header before it, then n bytes of junk with the fields (offset, format, values)"""
    addr = t.bytes(bytes(0x18))
    b = bytearray(t.rng.getrandbits(8) for _ in range(n))
    for off, fmt, vals in fields:
        struct.pack_into(fmt, b, off, *vals)
    t.bytes(bytes(b))
    return addr + 0x18


def _group(t, travel=None, count=None, state=None, timer=None):
    """a group's work (0x1C bytes)"""
    rng = t.rng
    if travel is None:
        travel = rng.choice((0.0, 0.2, 0.225, 0.3, 0.7, 0.725, 0.8, 1.45, 1.46, 2.0, rng.uniform(0, 2)))
    if count is None:
        count = rng.choice((0, 1, 3, 4))
    if state is None:
        state = t.u32(0, 1)
    if timer is None:
        timer = rng.choice((0, 300, 301, 302, t.u32(0, 600)))
    edge = (0.0, 0.5, 0.99, 0.9999, 1.0, rng.uniform(0, 1))
    return _work(t, 0x1C, [(8, '<BBH', (state, count, timer)),
                           (0xC, '<2f', (rng.choice(edge), rng.choice(edge))),
                           (0x14, '<2f', (travel, rng.choice((0.0, 0.001, 0.00124, 0.00125, 0.0013, 0.0125))))])


_CALLS = [0]


def _next():
    """which of the 25 calls this is (so each case is run at least once, whatever the random numbers)"""
    _CALLS[0] += 1
    return _CALLS[0] % 25


def serpent_group_update(t):
    t.ret = None
    k = _next()
    t.poke32(STAGE_POS, _f((100.0, 100.0, 7500.0, 100.0, 100.0, 7499.0, 7501.0, 9000.0)[k % 8]))
    state = 2 if k == 9 else 0 if k % 3 == 0 else 1
    timer = (299, 300, 301, 302, 0, t.u32(0, 600))[(k // 3) % 6]
    count = 0 if k == 5 else t.rng.choice((1, 4, 200))
    g = _group(t, count=count, state=state, timer=timer)
    if state == 1:
        speed = (0.00125, 0.0012, 0.0013, 0.0, 0.00124)[k % 5]
        struct.pack_into('<f', t.mem, g - 0x8CD00000 + 0x18, speed)
    return [g]


def serpent_group_create(t):
    t.ret = 'r0'
    _Calls(t).replace(PART_MAKE, 'pipip', ret=0)
    _Calls(t).replace(OBJ_MAKE, 'ppiiipp')
    _Calls(t).replace(NODES_OPEN, 'i', ret=t.buf(0x80))
    _Calls(t).replace(MOTION_STEP, 'iiipf')
    if t.u32(0, 3) == 0:
        _Calls(t).replace(TASK_CREATE, 'ppii>p', ret=0)
    return []


def serpent_create(t):
    t.ret = 'r0'
    _Calls(t).replace(NODES_OPEN, 'i', ret=t.buf(0x80))
    if _next() % 4 == 0:
        _Calls(t).replace(TASK_CREATE, 'ppii>p', ret=0)
    g = _group(t)
    kind = t.rng.choice((0, 1, 0x100, 0x101, 2))
    mode = t.rng.choice((0, 0, 1, 0x100, 0x101, 5))
    return [g, kind, mode]


def _serpent(t, state, mode, hp=1, timer=None, travel=None, hit=None):
    """a serpent's work (0xE4 bytes) in a state, its group beside it"""
    g = _group(t, travel=travel)
    if timer is None:
        timer = t.u32(0, 0x8000)
    b = bytearray(t.rng.getrandbits(8) for _ in range(0xE4))
    b[0] = t.rng.choice((0, 1, 255)) if hit is None else hit
    b[1] = 8
    b[2] = state
    b[4] = t.rng.choice((0, 0, 1))
    b[5] = t.rng.choice((0, 1, 1, 7))
    b[6] = t.rng.choice((0, 1, 0, 1, 0x80, 0xFF))
    b[7] = mode
    struct.pack_into('<I', b, 8, g)
    struct.pack_into('<3f', b, 0xC, *[t.rng.uniform(-30, 30) for _ in range(3)])
    struct.pack_into('<3f', b, 0x18, *[t.rng.uniform(-1, 1) for _ in range(3)])
    struct.pack_into('<3i', b, 0x24, *[t.rng.choice((0, 0x1000, -0x1000, t.u32(0, 0xFFFF))) for _ in range(3)])
    struct.pack_into('<H', b, 0x3C, hp)
    struct.pack_into('<i', b, 0x74, timer)
    struct.pack_into('<6f', b, 0x78, *[t.rng.uniform(-30, 30) for _ in range(6)])
    hdr = t.bytes(bytes(0x18))
    t.bytes(bytes(b))
    return hdr + 0x18


# (state, mode, hp, timer, group travel, hit): the cases the 25 calls go through in turn
CASES = [
    (0, 0, 9, None, 0.5, 0), (0, 1, 9, None, 0.5, 0),
    (1, 0, 9, 0x7FA0, 0.5, 0), (1, 0, 9, 0x7F9F, 0.5, 0), (1, 1, 9, 0x7FA0, 0.5, 0), (1, 1, 9, 0x7F9F, 0.5, 0),
    (1, 0, 9, 0x4000, 0.5, 0), (1, 1, 9, 0x4000, 0.5, 0),
    (2, 0, 9, 0x7F00, 0.5, 0), (2, 0, 9, 0x7EFF, 0.5, 0), (2, 0, 9, 0x2000, 0.5, 0),
    (2, 1, 9, 0x78, 0.5, 0), (2, 1, 9, 0x77, 0.5, 0), (2, 1, 9, 0x79, 0.5, 0),
    (3, 0, 9, None, 1.45, 0), (3, 1, 9, None, 1.46, 0), (3, 0, 9, None, 1.0, 0),
    (4, 0, 9, None, 0.5, 0), (4, 1, 9, None, 0.5, 1), (5, 0, 9, None, 0.5, 0),
    (0, 0, 0, None, 0.2, 0), (1, 0, 0, None, 0.225, 0), (2, 0, 0, None, 0.3, 0), (3, 0, 0, None, 0.725, 0),
    (4, 0, 0, None, 0.8, 0), (200, 1, 0, None, 0.3, 0),
]


def serpent_update(t):
    t.ret = None
    c = _Calls(t)
    c.replace(KILL_FX_B, 'ippfi', mem=((1, 4, 0, 4), (2, 3, 0, 4)))
    c.replace(STAGE_BAR_SET, 'p')
    c.replace(0x8C0984D4, 'pif', mem=((0, 6, 0, 4),))
    c.replace(SND_SHOT_PLAY, 'pi', mem=((0, 3, 0, 4),))
    c.replace(MOTION_STEP, 'iiipf')
    c.replace(NJ_PUSH, '')
    c.replace(NJ_POP, '')
    c.replace(NJ_TRANSLATE_EX, 'p', mem=((0, 3, 0, 4),))
    c.replace(NJ_ROTATE_Y, '-i')
    c.replace(NJ_TRANSLATE, '-fff')
    c.replace(NJ_GET_TRANSLATION, '--', put=((1, [_f(t.rng.uniform(-5, 5)) for _ in range(3)]),))
    for k in range(3):
        t.poke32(STAGE + 0x144 + 4 * k, t.u32(0, 0xFFFF))
    t.poke32(STAGE + 0x158, _f(t.rng.uniform(0, 10)))
    state, mode, hp, timer, travel, hit = CASES[_next() % len(CASES)]
    return [_serpent(t, state, mode, hp, timer, travel, hit)]


def serpent_end(t):
    t.ret = None
    _Calls(t).replace(NODES_CLOSE, 'p')
    return [_serpent(t, 0, 0)]
