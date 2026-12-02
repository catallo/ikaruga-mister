"""tests for match/src/sweep_bar.c (tools/difftest.py; match/GUIDE.md says how they are written)"""
import struct

from common import ARENA
from model import _Calls

TASK_CREATE = 0x8C079314
SIGS = {
    'task_create': 'ppii>p', 'task_end': 'p', 'FUN_8c09d524': 'p',
}


def _bar(t, sweep, rgb):
    """a sweep bar's work (0x88 bytes, junk in the strips) with its task header before it; returns the work"""
    b = bytearray(t.rng.randrange(256) for _ in range(0x88))
    struct.pack_into('<3B', b, 0x80, *rgb)
    struct.pack_into('<f', b, 0x84, sweep)
    return t.bytes(bytes(0x18) + bytes(b)) + 0x18


def sweep_bar_update(t):
    t.ret = None
    sweep = t.rng.choice((-20.0, 0.0, 300.0, 316.0, 318.0, 632.0, 636.0, 639.0, 1040.0, 1040.5, 1100.0,
                          t.rng.uniform(-50.0, 1100.0)))
    rgb = t.rng.choice(((199, 199, 199), (200, 200, 200), (0, 255, 150), (255, 0, 199), (1, 2, 3)) + (
        (t.u32(0, 255), t.u32(0, 255), t.u32(0, 255)),))
    return [_bar(t, sweep, rgb)]


def sweep_bar_create(t):
    t.ret = None
    c = _Calls(t)
    work = t.bytes(bytes(0x18 + 0x88)) + 0x18
    c.replace(TASK_CREATE, 'ppii>p', ret=work if t.u32(0, 3) else 0, tag=1)
    return []
