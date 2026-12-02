"""tests for match/src/mode03.c (tools/difftest.py; match/GUIDE.md says how they are written). The scene's task is
4 bytes (its header before it). The bank and the fades are shallow (the disc and the screen); the bank's state is
steered by a recorder that returns 0 or not."""
import struct

from model import _Calls

BANK_STATE = 0x8C07F6A8
SIDE_POS = 0x8C07CB64
BANK_LOAD_BG = 0x8C07F670
FADE_SET = 0x8C07A3FC
SPRITE_DRAW_POS = 0x8C07C5F0


def _bits(v):
    return struct.unpack('<I', struct.pack('<f', v))[0]
SIGS = {
    'task_create': 'ppii>p', 'task_end': 'p', 'bank_state': 'i>i', 'fade_start': 'iiiii>p', 'fade_set': 'iiii',
    'bank_load_bg': 'pip>i',
}


def _work(t, state, timer, loaded):
    w = bytearray(4)
    struct.pack_into('<HBB', w, 0, timer, state, loaded)
    return t.bytes(bytes(0x18) + bytes(w)) + 0x18


def mode03_update(t):
    """each state: state 0 with bank 2 loaded or not (the recorder's answer), 1 at 300 and past, 2 at 90, 3 to the title"""
    t.shallow = True
    t.ret = None
    _Calls(t).replace(BANK_STATE, 'i', t.rng.choice((0, 0, 1, 2, 3)), 1)
    state = t.rng.choice((0, 0, 1, 1, 2, 2, 3, 4))
    timer = t.rng.choice((0, 1, 89, 90, 299, 300, 301, 0x1234))
    return [_work(t, state, timer, t.rng.choice((0, 1)))]


def mode03_draw(t):
    """the draw: once bank 2 is loaded, the sprite at the side position (deep: side_pos runs, the sprite is noted)"""
    t.ret = None
    _Calls(t).replace(SPRITE_DRAW_POS, 'ii-i', 0, 3, mem=((2, 3, 0, 4),))
    _Calls(t).replace(SIDE_POS, 'i-ff', 0, 2, put=((1, [_bits(t.rng.uniform(-300, 300)), _bits(t.rng.uniform(-300, 300))]),))
    return [_work(t, 0, 0, t.rng.choice((0, 1)))]


def mode03_handler(t):
    """the start: the task (deep: syMalloc sometimes gives 0, so the task is not made), bank 2 and the fade recorded"""
    t.ret = 'r0'
    _Calls(t).replace(BANK_LOAD_BG, 'pip', 0, 5, mem=((0, 1, 0, 4),))
    _Calls(t).replace(FADE_SET, 'iiii', 0, 6)
    return []
