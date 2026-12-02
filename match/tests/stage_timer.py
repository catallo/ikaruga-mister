"""tests for match/src/stage_timer.c (tools/difftest.py; match/GUIDE.md says how they are written). A timer's work is a
halfword of frames with its task header before it. Deep: task_end and players_dec_26 run as the game's."""
import struct

from model import _Calls

STAGE_SECTION_26 = 0x8C1E7D24 + 0x26
SIGS = {'players_dec_26': '', 'task_end': 'p', 'task_create': 'ppii>p'}


def timer_update(t):
    t.ret = None
    n = t.rng.choice((1, 2, 0, 0xFFFF, 0x8000, 0x7FFF, 0x100, t.rng.randrange(65536)))
    t.poke8(STAGE_SECTION_26, t.rng.randrange(256))
    return [t.bytes(bytes(0x18) + struct.pack('<H', n)) + 0x18]


def timer_make(t):
    t.ret = None
    work = t.bytes(bytes(t.rng.getrandbits(8) for _ in range(2))) + 0x18
    _Calls(t).replace(0x8C079314, 'ppii>p', ret=work if t.u32(0, 3) else 0, tag=1)
    return [t.u32(0, 0xFFFF)]
