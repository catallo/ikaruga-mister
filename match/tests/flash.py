"""tests for match/src/flash.c (tools/difftest.py; match/GUIDE.md says how they are written)"""
import struct

from model import _Calls

CAM = 0x8C1E7E90
G_FRAME_RUN = 0x8C174E04
SIGS = {
    'task_create': 'ppii>p', 'task_end': 'p', 'rand16': '>i', 'track_start': 'pp', 'track_step': 'p>i',
    'njPushMatrixEx': '', 'njPopMatrixEx': '', 'njTranslate': 'pfff', 'njTranslateEx': 'p',
    'sprite_draw_here_nearer': 'fiipi', 'sprite_draw_3d': 'iipi>i',
}


def _work(t, state=None, colour0=None, count=None, time=None, step=None):
    """a flash's work (0x4C bytes) with its task header (0x18) before it; made from random values; the track's
    steps are made here. Returns the work's address."""
    b = bytearray(0x4C)
    b[0] = state if state is not None else t.rng.choice((0, 1, 2, 0, 1, 2, 3))
    b[1] = colour0 if colour0 is not None else t.rng.choice((0, 5, 0x80, 0xF0, 0xFF, 0xFA, t.u32(0, 255)))
    b[2] = t.u32(0, 255)
    b[3] = t.u32(0, 255)
    b[4] = t.u32(0, 255)
    b[5] = t.rng.choice((0, 0x10, 0x02, 0x12, 0x01, 0x03))
    struct.pack_into('<3f', b, 8, t.rng.uniform(-30, 30), t.rng.uniform(-40, 40), t.rng.uniform(-2, 2))
    struct.pack_into('<3f', b, 0x18, t.rng.uniform(-2, 2), t.rng.uniform(-2, 2), t.rng.uniform(-2, 2))
    struct.pack_into('<f', b, 0x24, t.rng.uniform(0.9, 1.1))
    struct.pack_into('<2f', b, 0x28, t.rng.uniform(0.5, 2.0), t.rng.uniform(0.5, 2.0))
    struct.pack_into('<2i', b, 0x30, t.rng.randint(-0x8000, 0x8000), t.rng.choice((0, 3, -3, 40, -90, 200)))
    b[0x38] = step if step is not None else t.rng.choice((2, 3, 9, 20, 40, 255))
    struct.pack_into('<2H', b, 0x3A, time if time is not None else t.u32(0, 40),
                     count if count is not None else t.u32(0, 60))
    n = t.u32(1, 3)
    w = []
    for i in range(n):
        w += [t.u32(0, 0xFFFFFFFF), (t.rng.choice((0, 0x40000000)) if i + 1 < n else
                                     t.rng.choice((0x80000000, 0x40000000, 0))) | t.u32(0, 3)]
    struct.pack_into('<IIHH', b, 0x40, t.words(w), t.rng.getrandbits(32), t.u32(0, 0), t.u32(0, 3))
    return t.bytes(bytes(0x18) + bytes(b)) + 0x18


def flash_update(t):
    t.poke32(G_FRAME_RUN, t.rng.getrandbits(32))
    t.ret = None
    m = t.u32(0, 7)
    if m == 0:                              # colour exactly at its top: state 0 ends
        return [_work(t, state=0, colour0=0xFF - 0x14, step=0x14)]
    if m == 1:                              # the hold is over: it goes on to fading
        return [_work(t, state=1, time=20, count=21)]
    if m == 3:                              # the hold's count equal to its time: it stays
        return [_work(t, state=1, time=20, count=20)]
    if m == 6:                              # brightening, a long way from the top
        return [_work(t, state=0, colour0=5, step=9)]
    if m == 4:                              # fading, a long way from its end
        return [_work(t, state=2, colour0=0xF0, step=9)]
    if m == 5:                              # a state no bullet of the game makes: nothing is done with it
        return [_work(t, state=3)]
    if m == 2:                              # fading, and down to its last step: it ends
        return [_work(t, state=2, colour0=9, step=9)]
    return [_work(t)]


def flash_draw(t):
    cam = t.bytes(bytes(0x20))
    t.poke32(cam + 8, t.rng.randint(-500, 500) & 0xFFFFFFFF)
    t.poke32(CAM, cam)
    t.shallow = True
    t.ret = None
    return [_work(t)]


def flash_create(t):
    _Calls(t)
    t.ret = None
    pos = t.floats(3, -30.0, 30.0)
    vel = t.floats(3, -3.0, 3.0) if t.u32(0, 3) else 0
    return [t.u32(0, 0xFF), pos, vel, t.u32(0, 0xFFFF), t.rng.choice((0, 3, -3, 40, -90, 200)),
            t.rng.choice((0, 0, 3, 9, 40, 255)), t.rng.choice((0, 0, 5, 12, 40)),
            t.f(-10.0, 10.0), t.f(0.9, 1.1), t.f(0.5, 2.0)]
