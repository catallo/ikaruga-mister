"""tests for match/src/credits.c (tools/difftest.py; match/GUIDE.md says how they are written). The credits' rows are the
game's table (credits_rows) or a table the test builds (for the rows of other modes and the flags); the work is built per
case. The pads are Pad blobs where pad1_q points; the sounds, the fades, the sprites, the text and the bank are shallow:
noted with their arguments, not run. side_pos is noted too (the position it computes is an argument of text_draw)."""
import struct

from common import ARENA
from model import _Calls

PADS = 0x8C174D70                  # pad1_q: two Pad pointers (+0x10 pressed)
PLAY_MODE = 0x8C174E4C             # DAT_8c174e4c: the players in play
FADE_BUSY = 0x8C17540C             # fade_busy
STAGE_UNK17 = 0x8C1E7D3B           # stage_state_q +0x17
STAGE_FLAG2 = 0x8C1E7D4C           # stage_state_q +0x28: flags[2], no joining
DAT_174E40 = 0x8C174E40            # 0: the credits; else the ending's own task
CREDITS_ROWS = 0x8C114DA0          # credits_rows: 36 rows and the end
TASK_CREATE, RANK_CHECK = 0x8C079314, 0x8C0853E8

SIGS = {
    'side_pos': 'ipff', 'text_draw': 'ipb12i', 'sprite_text_draw': 'ib12p', 'sprite_draw_pos': 'iib12i>i',
    'snd_midi_vol': 'iii', 'fade_set': 'iiii', 'fade_start': 'iiiii>p', 'ending_end': '',
    'bank_load_ex': 'ipip>i', 'ending_bank_load': 'i>i', 'stage_cam_create_q': 'i', 'FUN_8c0d1f20': '',
    'rank_check': 'i>i', 'rank_start': 'i', 'task_create': 'ppii>p',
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


def _work(t, phase, row, y):
    """the credits' work (0xC bytes): the phase, the row's address, y"""
    return t.bytes(struct.pack('<iIf', phase, row, y))


def _text(t, s):
    return t.bytes(s + b'\0')


def _table(t, rows):
    """a table of rows (x, gap, flags, mode, arg) with the end after them, in the test's memory: its address"""
    data = b''.join(struct.pack('<ffIiI', x, g, f, m, a) for x, g, f, m, a in rows)
    return t.bytes(data + struct.pack('<ffIiI', -1.0, 0.0, 0, 0, 0))


# -- credits_draw ----------------------------------------------------------------------------------------------------
def credits_draw(t):
    """rows of text (the 16-dot font, or the sprite font by flags bit 1), sprites and other modes, from y above and below
    the screen's band; the table is the test's (1 to 4 rows) or the game's (the work's row the table's end at some)"""
    n = _next('credits_draw')
    t.shallow = True
    t.ret = None
    if n % 10 == 0:
        row = _table(t, [])                                     # the end at once: nothing drawn
    elif n % 5 == 1:
        row = CREDITS_ROWS + 20 * (n % 36)                      # the game's table, from some row on
    else:
        rows = []
        for k in range(t.u32(1, 4)):
            mode = (0, 1, 2, 0)[(n + k) % 4]
            flags = (0x24000000, 0x24000002, 0x25000000, 0x24000000 | t.u32(0, 1) * 2)[(n + k) % 4]
            arg = 0x20100 + t.u32(0, 0x3FF) if mode == 1 else _text(t, b'CREDIT %d' % k)
            rows.append((t.rng.uniform(-300, 300), t.rng.uniform(0, 200), flags, mode, arg))
        row = _table(t, rows)
    ys = (-260.0, 100.0, 230.0, 300.0, -40.0, 224.0, -240.0, 239.5)
    y = ys[n % len(ys)] if n % 3 == 0 else t.rng.uniform(-300, 300)
    return [_work(t, t.u32(0, 3), row, y)]


# -- credits_update --------------------------------------------------------------------------------------------------
def credits_update(t):
    """the phase (0 to 3, and one not), the row (the game's table, the first or near the end), y (above and below the band:
    the scroll moves the row on at -256), the fade (busy or not), the players in play and their pads (pressed or not),
    the stage's no-joining flag"""
    n = _next('credits_update')
    t.shallow = True
    t.ret = None
    phase = (0, 1, 1, 1, 2, 3, 3, 1, 4, 1)[n % 10]
    k = (0, 5, 34, 35, 20, 35, 1, 30)[n % 8]
    y = (320.0, -255.7, -100.0, -300.0, 250.0, -255.7, 0.0, -255.9)[(n // 2) % 8]
    t.poke8(FADE_BUSY, (0, 1)[(n // 3) % 2])
    t.poke8(PLAY_MODE, (0, 1, 2, 3)[(n // 4) % 4])
    t.poke8(STAGE_FLAG2, (0, 0, 1)[(n // 5) % 3])
    t.poke8(STAGE_UNK17, t.rng.choice((0, 1)))
    presses = (0, 0x10, 0x3070F, 0x20, 0x3070E)
    _pads(t, presses[n % 5], presses[(n // 5 + 2) % 5])
    t.poke32(DAT_174E40, 0)
    return [_work(t, phase, CREDITS_ROWS + 20 * k, y)]


# -- ending_bank_load ------------------------------------------------------------------------------------------------
def ending_bank_load(t):
    """the bank ENDING with the async flag as given (0, or 1): the bank's name and table are the game's"""
    t.shallow = True
    t.ret = 'r0'
    return [t.u32(0, 1)]


# -- mode12_handler --------------------------------------------------------------------------------------------------
def mode12_handler(t):
    """the scene's start: the credits' task (or the ending's, DAT_8c174e40 set), made or not (no memory: its phase is not
    set); the play modes for the rankings (rank_check says for or not), the stage's flag unk_17; the fades"""
    n = _next('mode12_handler')
    t.shallow = True
    t.ret = 'r0'
    c = _Calls(t)
    buf = t.buf(0x24)
    t.poke8(DAT_174E40, (0, 1)[n % 2])
    t.poke8(PLAY_MODE, (0, 1, 2, 3)[(n // 2) % 4])
    t.poke8(STAGE_UNK17, (0, 0, 1)[(n // 8) % 3])
    c.replace(TASK_CREATE, 'ppii', ret=0 if n % 5 == 4 else buf, tag=1)
    c.replace(RANK_CHECK, 'i', ret=(0, 1)[(n // 3) % 2], tag=2)
    return []
