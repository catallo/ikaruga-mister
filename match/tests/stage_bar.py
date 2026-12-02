"""tests for match/src/stage_bar.c (tools/difftest.py; match/GUIDE.md says how they are written)"""
import struct

from model import _Calls

TASK_CREATE = 0x8C079314
CAM, BAR = 0x8C1E7E90, 0x8C1FFDE0
SECTION = 0x8C0E0420

SIGS = {
    'task_create': 'ppii>p', 'calc_point_rot': 'pp', 'translation_rot': 'p',
}


def _bar(t, state, start, end, timer):
    """the stage bar's work (0xC8 bytes): three quads of random vertices, then start, end, timer, state"""
    b = bytearray(0xC8)
    for i in range(12):
        struct.pack_into('<3f', b, 16 * i, t.rng.uniform(-600, 600), t.rng.uniform(-400, 400),
                         t.rng.uniform(0.5, 2.0))
        struct.pack_into('<I', b, 16 * i + 12, t.rng.getrandbits(32))
    struct.pack_into('<3HB', b, 0xC0, start, end, timer, state)
    return t.bytes(bytes(b))


def _places(t):
    """a start and an end of a section, by the case: no start and an end below 400, or at least 400; a start with
    an end below 400; a start above 400 (the bar's loop) and an end at least 400; a start up to 400"""
    case = t.u32(0, 4)
    if case == 0:
        return 0, t.u32(0, 399)
    if case == 1:
        return 0, t.u32(400, 800)
    if case == 2:
        return t.u32(1, 399), t.u32(0, 399)
    if case == 3:
        return t.u32(401, 800), t.u32(400, 800)
    return t.u32(1, 400), t.u32(400, 800)


def stage_bar_update(t):
    r = t.u32(0, 6)                                           # states 0 (half the calls), 1, 2, and past 2
    state = 0 if r < 3 else (1 if r == 3 else (2 if r == 4 else t.u32(3, 255)))
    start, end = _places(t)
    timer = t.u32(0, 0x64) if t.u32(0, 1) else t.u32(0x5A, 0x64)
    return [_bar(t, state, start, end, timer)]


def stage_hud_create_q(t):
    if t.u32(0, 1):
        _Calls(t).replace(TASK_CREATE, 'ppii>p', ret=0)     # no memory: no bar
    return []


def stage_bar_set(t):
    work = _bar(t, t.u32(0, 2), 0, 0, 0)
    t.poke32(BAR, work)
    section = t.u32(0, 3)
    t.poke8(SECTION, section)
    ev = bytearray(16)
    ev[0xC] = section if t.u32(0, 3) else t.u32(0, 255)
    struct.pack_into('<2H', ev, 8, t.u32(0, 800), t.u32(0, 800))
    return [t.bytes(bytes(ev)) + 0]


def _camera(t):
    cam = t.bytes(bytes(0x20))
    t.poke32(cam + 8, t.rng.randint(-500, 500) & 0xFFFFFFFF)
    t.poke32(CAM, cam)


def hud_point_turn(t):
    t.shallow = True
    _camera(t)
    t.ret = None
    return [t.floats(3, -30.0, 30.0), t.floats(3, -30.0, 30.0)]


def hud_point_place(t):
    t.shallow = True
    _camera(t)
    t.ret = None
    return [t.floats(3, -30.0, 30.0)]
