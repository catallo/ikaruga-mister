"""tests for match/src/screen.c (tools/difftest.py; match/GUIDE.md says how they are written)"""
import struct

from common import ARENA, TASK_LISTS, _tasks

FADE_QUAD, FADE_LOCK, FADE_BUSY = 0x8C0DD9DC, 0x8C175408, 0x8C17540C
FADE_UPDATE = 0x8C07A610

SIGS = {
    'fade_set': 'iiii', 'fade_reset': '', 'view_reset': '', 'FUN_8c07f640': 'pip', 'FUN_8c07afb0': 'i',
}


def screen_init(t):
    t.shallow = True
    return []


def _quad_colours(t):
    for i in range(4):
        t.poke32(FADE_QUAD + 16 * i + 12, t.rng.choice((0, t.rng.getrandbits(32), t.rng.getrandbits(24))))


def fade_draw(t):
    t.shallow = True
    _quad_colours(t)
    t.poke32(0x8C175098, t.u32(0, 5))
    return []


def color_split(t):
    return [t.rng.getrandbits(32) for _ in range(4)] + [t.buf(64)]


def _colour(t):
    """a colour's four channels: bytes, or (on some calls) any 32-bit numbers, whose top bit the game converts
    as a signed int and corrects by 2**32"""
    if t.rng.random() < 0.5:
        return t.words([t.rng.getrandbits(32) for _ in range(4)])
    return t.words([t.u32(0, 255) for _ in range(4)])


def color_lerp(t):
    return [t.f(0.0, 1.0), _colour(t), _colour(t), t.buf(4)]


def _fade(t, state):
    """a fade task's work, with its task header before it"""
    hdr = t.bytes(bytes(0x18))
    body = struct.pack('<I', state) + b''.join(struct.pack('<I', t.u32(0, 255)) for _ in range(32))
    body += struct.pack('<ff', t.rng.uniform(0.0, 1.2), t.rng.choice((0.25, 1 / 30.0, 1 / 60.0, 1.0)))
    t.bytes(body)
    return hdr + 0x18


def fade_update(t):
    _quad_colours(t)
    t.poke8(FADE_BUSY, t.u32(0, 1))
    return [_fade(t, t.u32(0, 2))]


def fade_start(t):
    t.poke8(FADE_LOCK, t.rng.choice((0, 0, 0, 1)))
    t.ret = 'r0'
    # frames with the top bit set are converted as a signed int, then corrected by 2**32 (as the game does)
    return [t.rng.getrandbits(32) for _ in range(4)] + [t.u32(1, 120) if t.rng.random() < 0.7 else t.u32(0x80000000, 0xFFFFFFFF)]


def fade_stop(t):
    lock = t.rng.choice((0, 0, 1))
    t.poke8(FADE_LOCK, lock)
    t.poke8(FADE_BUSY, 1)
    a = _tasks(t, t.u32(0, 5))
    for x in a:
        if t.u32(0, 1):
            struct.pack_into('<I', t.mem, x - ARENA + 4, FADE_UPDATE)
    if a:
        t.poke32(TASK_LISTS, a[0])
        t.poke32(TASK_LISTS + 4, a[-1])
    return []


def tex_reload_flush(t):
    t.shallow = True
    n = t.u32(0, 6)
    t.poke8(0x8C17515C, n)
    for i in range(n * 3):
        t.poke32(0x8C17509C + 4 * i, t.rng.getrandbits(32))
    return []
