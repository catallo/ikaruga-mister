"""tests for match/src/mode_end.c (tools/difftest.py; match/GUIDE.md says how they are written). The ending's update
task's work (timer, phase) is built per case; the pads are Pad blobs where pad1_q points; the bank load, the sprite, the
fades, the records and the scene's routines are shallow: noted with their arguments, not run."""
import struct

from common import ARENA

PADS = 0x8C174D70
PLAY_MODE = 0x8C174E4C              # DAT_8c174e4c: the players in play (bits 0, 1)
G_MODE = 0x8C174E28
DAT_174E20 = 0x8C174E20             # practice flag
DAT_174E0C = 0x8C174E0C
FADE_BUSY = 0x8C17540C              # fade_busy (DAT_8c17540c)
DAT_175984 = 0x8C175984
DAT_1E7CC8 = 0x8C1E7CC8
DAT_1E7D3C = 0x8C1E7D3C

SIGS = {
    'bank_load_ex': 'ipip>i', 'sprite_draw_pos': 'iipi', 'fade_set': 'iiii', 'fade_start': 'iiiii>p',
    'backup_add_game': 'i', 'backup_add_time': '', 'FUN_8c080a20': '', 'FUN_8c08531c': '',
}
_CALLS = {}


def _next(name):
    """which of the 25 calls of this routine's test this is, counted per routine"""
    _CALLS[name] = _CALLS.get(name, 0) + 1
    return _CALLS[name] % 25


def _pads(t, pressed0, pressed1):
    """the two pads (0x34 bytes each), pressed (+0x10) as given, where pad1_q points"""
    for i, v in enumerate((pressed0, pressed1)):
        a = t.buf(0x34)
        struct.pack_into('<I', t.mem, a - ARENA + 0x10, v)
        t.poke32(PADS + 4 * i, a)


def _work(t, timer, phase):
    b = bytearray(t.rng.getrandbits(8) for _ in range(0x18))
    struct.pack_into('<H', b, 0, timer)
    b[2] = phase
    return t.bytes(bytes(b))


def ending_logo_draw(t):
    t.shallow = True
    t.ret = None
    return []


def ending_update(t):
    """phases 0 to 3; in phase 1 the timer's end or a press on either pad (in play) fades and moves on; phase 2 waits for
    the fade, then the records and the scene (2 from the practice, else 4 with DAT_8c1e7d3c's routine or not)"""
    n = _next('ending_update')
    t.shallow = True
    phase = (0, 1, 1, 1, 1, 2, 2, 2, 2, 3)[n % 10]
    t.poke8(FADE_BUSY, (0, 1)[(n // 10) % 2])
    t.poke8(PLAY_MODE, (1, 2, 3, 0)[n % 4])
    t.poke8(DAT_174E20, (0, 1)[(n // 2) % 2])
    t.poke8(DAT_1E7D3C, (0, 1)[(n // 3) % 2])
    _pads(t, (0x10, 0x3070F, 0, 0x20)[n % 4], (0, 0x1, 0x3070F, 0x40)[(n // 4) % 4])
    t.ret = None
    return [_work(t, (0x834, 1, 2, 0)[n % 4], phase)]


def ending_end(t):
    n = _next('ending_end')
    t.shallow = True
    t.poke8(DAT_174E20, (0, 1)[n % 2])
    t.ret = None
    return []
