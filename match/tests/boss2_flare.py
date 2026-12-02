"""tests for match/src/boss2_flare.c (tools/difftest.py; match/GUIDE.md says how they are written)"""
import struct

from model import _Calls

CAM = 0x8C1E7E90
TASK_CREATE, TASK_END = 0x8C079314, 0x8C079474
SIGS = {'task_create': 'ppii>p', 'task_end': 'p', 'njPushMatrixEx': '', 'njPopMatrixEx': '',
        'njTranslate': 'ifff', 'sprite_draw_here_z': 'fiipi'}

_CALLS = [0]


def _next():
    """which of the 25 calls this is (so each case is run at least once, whatever the random numbers)"""
    _CALLS[0] += 1
    return _CALLS[0] % 25


def _work(t, b):
    """a task's work (its 0x18-byte header before it): the bytes b"""
    hdr = t.bytes(bytes(0x18))
    t.bytes(bytes(b))
    return hdr + 0x18


def _flare(t, state, alpha, timer, size, kind=None):
    """a flare's work (0x1C bytes)"""
    b = bytearray(t.rng.getrandbits(8) for _ in range(0x1C))
    struct.pack_into('<3f', b, 0, *[t.rng.uniform(-30, 30) for _ in range(3)])
    struct.pack_into('<H', b, 0xC, timer)
    b[0xE], b[0xF] = state, alpha
    b[0x10] = t.rng.choice((0, 1, 0, 1, 2)) if kind is None else kind
    struct.pack_into('<2f', b, 0x14, size, t.rng.choice((size, 1.5, 0.3)))
    return _work(t, b)


# (state, alpha, timer, size): the 25 calls go through these in turn
UPDATE_CASES = [
    (0, 0x00, 0, 2.0), (0, 0x10, 0, 1.0), (0, 0xEF, 0, 1.5), (0, 0xF0, 0, 0.5), (0, 0xFF, 0, 2.0),
    (1, 0x80, 0, 2.0), (1, 0x80, 60, 1.02), (1, 0x80, 61, 1.0), (1, 0x80, 0xFFFF, 3.0),
    (2, 0x00, 5, 2.0), (2, 0x11, 5, 1.0), (2, 0x05, 5, 1.5), (2, 0x22, 0, 0.5),
    (3, 0x40, 0, 2.0), (4, 0x00, 0, 1.0), (9, 0x90, 70, 1.7),
    (0, 0xFE, 0, 1.0), (1, 0x00, 30, 2.0), (2, 0x33, 9, 1.01),
    (0, 0x01, 0, 2.5), (1, 0xFF, 99, 1.1), (2, 0x00, 0, 0.9),
    (0, 0xFF, 0, 1.0), (1, 0x10, 60, 2.0), (2, 0x44, 3, 1.99),
]


def boss2_flare_update(t):
    t.ret = None
    c = _Calls(t)
    c.replace(TASK_END, 'p')
    st, alpha, timer, size = UPDATE_CASES[_next() - 1]
    return [_flare(t, st, alpha, timer, size)]


def boss2_flare_draw(t):
    t.ret = None
    t.shallow = True
    dist = t.rng.randint(-500, 500)
    cam = t.bytes(bytes(0x20))
    t.poke32(cam + 8, dist & 0xFFFFFFFF)
    t.poke32(CAM, cam)
    kind = _next() % 2
    return [_flare(t, t.rng.choice((0, 1)), t.rng.randint(0, 255), 0, t.rng.uniform(0.5, 2.5), kind=kind)]


def boss2_flare_create(t):
    t.ret = None
    k = _next() - 1
    arm = t.buf(0x1C)
    c = _Calls(t)
    c.replace(TASK_CREATE, 'ppii>p', ret=0 if k % 6 == 5 else arm)
    pos = t.floats(3, -30, 30)
    return [k % 2, pos]


def boss2_mix(t):
    t.ret = 'r0'
    return [t.f(-0.25, 1.25)]
