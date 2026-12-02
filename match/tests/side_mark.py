"""tests for match/src/side_mark.c (tools/difftest.py; match/GUIDE.md says how they are written). The mark's task is made
by a recorder (task_create returns a work of 0x10 bytes, or 0 for one call in five); its draw notes its sprites and
its end (task_end) with the arguments; the stage's start calls side_mark_make, noted. g_frame chooses the frames of the
draw (12 of every 16 show the sprites); the timer runs out in some calls."""
import struct

from common import ARENA
from model import _Calls

TASK_CREATE, TASK_END = 0x8C079314, 0x8C079474
G_FRAME, G_ATTRACT = 0x8C174E00, 0x8C174E48
BACKUP_13, GLOBAL_14 = 0x8C1E4057, 0x8C174E14

SIGS = {
    'task_end': 'p', 'sprite_draw_pos': 'iib12i>i', 'side_mark_make': 'c',
}
_CALLS = {}


def _next(name):
    """which call of this routine's test this is, counted per routine (from 1)"""
    _CALLS[name] = _CALLS.get(name, 0) + 1
    return _CALLS[name]


# -- side_mark_make --------------------------------------------------------------------------------------------------
def side_mark_make(t):
    """a mark made for colour 0 or 1 (or any byte: only the low bits are the argument); the task's work gets the colour,
    the timer 240 and the place; for one call in five the task cannot be made (0), and nothing is set"""
    n = _next('side_mark_make')
    t.shallow = False
    buf = t.buf(0x10)
    c = _Calls(t)
    c.replace(TASK_CREATE, 'ppii', ret=0 if n % 5 == 0 else buf, tag=1)
    t.ret = None
    return [t.rng.getrandbits(8) if n % 2 else n % 2]


# -- side_mark_draw --------------------------------------------------------------------------------------------------
def side_mark_draw(t):
    """the mark drawn: its timer (240, or 1 so that it ends) goes down; g_frame's low bits decide whether the sprites
    show; colour 0 draws two sprites, the others three; the call that ends notes task_end"""
    n = _next('side_mark_draw')
    t.shallow = True
    t.poke32(G_FRAME, [0, 5, 11, 12, 15, 3, 13, 7][n % 8] | t.rng.getrandbits(32) & ~15)
    colour = n % 2
    timer = 1 if n % 5 == 0 else t.rng.randint(2, 300)
    b = bytearray(t.rng.getrandbits(8) for _ in range(16))
    struct.pack_into('<BBHfff', b, 0, colour, 0, timer, 296.0, 240.0, 1.0017)
    work = t.bytes(bytes(b))
    t.ret = None
    return [work]


# -- side_mark_start -------------------------------------------------------------------------------------------------
def side_mark_start(t):
    """the stage's start in a game and in the attract, with the backup's byte and the choice: the marks made for colour
    0 (backup 0, or the choice 0 when the backup is 3) and colour 2 (1); other colours make none"""
    n = _next('side_mark_start')
    combos = ((1, 0, 0), (0, 0, 0), (0, 2, 0), (0, 1, 0), (0, 3, 0), (0, 3, 2), (0, 3, 1), (0, 3, 5))
    attract, backup, choice = combos[n % len(combos)]
    t.shallow = True
    t.poke8(G_ATTRACT, attract)
    t.poke8(BACKUP_13, backup)
    t.poke8(GLOBAL_14, choice)
    t.ret = None
    return []
