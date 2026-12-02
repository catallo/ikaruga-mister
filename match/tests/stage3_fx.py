"""tests for match/src/stage3_fx.c (tools/difftest.py; match/GUIDE.md says how they are written). The tasks are made by a
recorder (task_create returns the test's work, or 0 for one call in four or five); the sprites are noted with their
arguments and the pos (5 words) they read; task_end is noted. What the routines call of the game's own (__l_divs,
players_dec_26) runs as the game's."""
import struct

from common import ARENA
from model import _Calls

TASK_CREATE, TASK_END, SPRITE_DRAW_POS = 0x8C079314, 0x8C079474, 0x8C07C5F0
PAUSE_END = 0x8C174E30
PLACES = (0x8C116F08, 0x8C116EFC, 0x8C116EF0)      # the caption places (sprite_draw_pos's pos)
CAPTION_IDS = (0x50300, 0x50602, 0x50704, 0x50400, 0x50402, 0x50704)

_CALLS = {}


def _next(name):
    """which call of this routine's test this is, counted per routine (from 1)"""
    _CALLS[name] = _CALLS.get(name, 0) + 1
    return _CALLS[name]


# -- stage3_ship_make ------------------------------------------------------------------------------------------------
def stage3_ship_make(t):
    """the ships' task made (the work's halfwords cleared); for one call in five the task cannot be made (0)"""
    n = _next('stage3_ship_make')
    t.shallow = False
    buf = t.buf(0x10)
    c = _Calls(t)
    c.replace(TASK_CREATE, 'ppii', ret=0 if n % 5 == 0 else buf, tag=1)
    t.ret = None
    return []


# -- stage3_ship_flag_set --------------------------------------------------------------------------------------------
def stage3_ship_flag_set(t):
    """the blink flag set to 0, 1 or any value"""
    n = _next('stage3_ship_flag_set')
    t.shallow = False
    t.ret = None
    return [(0, 1, 2, t.rng.getrandbits(32))[n % 4]]


# -- stage3_caption_make ---------------------------------------------------------------------------------------------
def stage3_caption_make(t):
    """a caption made for each sprite (its place by the sprite: 0x50300, 0x50602 and 0x50704, the others); for one
    call in four the task cannot be made (0), and nothing is set"""
    n = _next('stage3_caption_make')
    t.shallow = False
    buf = t.buf(0xC)
    c = _Calls(t)
    c.replace(TASK_CREATE, 'ppii', ret=0 if n % 4 == 0 else buf, tag=1)
    t.ret = None
    return [CAPTION_IDS[n % len(CAPTION_IDS)], t.rng.getrandbits(16)]


# -- stage3_caption_update -------------------------------------------------------------------------------------------
def stage3_caption_update(t):
    """a caption's count goes up; past its frames (the count is one more than them) its task ends; the count 0xFFFF
    wraps to 0 and does not end it"""
    n = _next('stage3_caption_update')
    t.shallow = False
    c = _Calls(t)
    c.replace(TASK_END, 'p', tag=1)
    frames = t.rng.randint(0, 6)
    count = (frames, frames - 1, 0xFFFF, t.rng.randint(0, 10))[n % 4]
    if count == 0xFFFF or count < 0:
        count = count & 0xFFFF
    w = t.bytes(struct.pack('<IIHH', t.rng.choice(PLACES), t.rng.getrandbits(32), frames, count))
    t.ret = None
    return [w]


# -- stage3_caption_draw ---------------------------------------------------------------------------------------------
def stage3_caption_draw(t):
    """a caption's draw: its alpha is 255 in the middle, up over its first 15 frames (the count below 15), down over the
    last 15 (the frames left below 15), and the frames left can be negative (the count one past the frames); its two
    sprites are noted with their place"""
    n = _next('stage3_caption_draw')
    t.shallow = False
    c = _Calls(t)
    c.replace(SPRITE_DRAW_POS, 'iipi', ret=0, tag=1, mem=((2, 5, 0, 4),))
    k = n % 6
    frames = t.rng.randint(20, 80)
    if k == 1:                              # the count 15 with frames left under 15: the fade out's first frame
        frames = t.rng.randint(16, 29)
        count = 15
    elif k == 2:                            # the count past the frames by 1 to 30: the left goes down to -30
        count = frames + t.rng.randint(1, 30)
    elif k == 4:                            # frames left 0 to 14: the fade out
        count = frames - t.rng.randint(0, 14)
    elif k == 0:
        count = t.rng.randint(0, 14)        # the fade in
    else:
        count = t.rng.randint(15, 60)       # the middle, or the fade out
    w = t.bytes(struct.pack('<IIHH', PLACES[n % 3], t.rng.choice((0x50300, 0x50602, 0x50400)), frames, count))
    t.ret = None
    return [w]


# -- stage3_pause_count ----------------------------------------------------------------------------------------------
def stage3_pause_count(t):
    """the pause's count (in the draw): at the last frame pause_end is set and the task ends; before it, nothing"""
    n = _next('stage3_pause_count')
    t.shallow = False
    c = _Calls(t)
    c.replace(TASK_END, 'p', tag=1)
    t.poke8(PAUSE_END, t.rng.choice((0, 1)))
    value = 1 if n % 3 else t.rng.randint(2, 50)
    w = t.bytes(struct.pack('<i', value) + bytes(t.rng.randrange(256) for _ in range(4)))
    t.ret = None
    return [w]


# -- stage3_pulse_update ---------------------------------------------------------------------------------------------
def stage3_pulse_update(t):
    """the pulse's count goes down; at 0 its task ends"""
    n = _next('stage3_pulse_update')
    t.shallow = False
    c = _Calls(t)
    c.replace(TASK_END, 'p', tag=1)
    value = 1 if n % 3 else t.rng.randint(2, 50)
    w = t.bytes(struct.pack('<i', value) + bytes(t.rng.randrange(256) for _ in range(4)))
    t.ret = None
    return [w]


# -- stage3_pulse_draw -----------------------------------------------------------------------------------------------
def stage3_pulse_draw(t):
    """the pulse drawn: its count's low 6 bits make the triangle (both sides of 31), its alpha and scale follow; the
    sprite 0x50100 is noted at its place, with the scale it has been given"""
    n = _next('stage3_pulse_draw')
    t.shallow = False
    c = _Calls(t)
    c.replace(SPRITE_DRAW_POS, 'iipi', ret=0, tag=1, mem=((2, 5, 0, 4),))
    value = (t.rng.getrandbits(32) & ~63) | (0, 31, 63, 32, 30, 1)[n % 6]
    w = t.bytes(struct.pack('<I', value) + bytes(t.rng.randrange(256) for _ in range(4)))
    t.ret = None
    return [w]


# -- stage3_fx_make --------------------------------------------------------------------------------------------------
def stage3_fx_make(t):
    """the pause (kind 0: g_paused_q 2, its task with the frames), the pulse (kind 1), and other kinds (nothing); for
    one call in four the task cannot be made (0), and the frames are not set"""
    n = _next('stage3_fx_make')
    t.shallow = False
    buf = t.buf(0x10)
    c = _Calls(t)
    c.replace(TASK_CREATE, 'ppii', ret=0 if n % 4 == 3 else buf, tag=1)
    kind = (0, 1, 0, 2, 1, 0xFFFFFFFF)[n % 6]
    t.ret = None
    return [kind, t.rng.getrandbits(32)]


# -- stage3_timer_update ---------------------------------------------------------------------------------------------
def stage3_timer_update(t):
    """the timer's frames go down; at 0 a player is taken (players_dec_26, the game's own) and the task ends"""
    n = _next('stage3_timer_update')
    t.shallow = False
    c = _Calls(t)
    c.replace(TASK_END, 'p', tag=1)
    value = 1 if n % 3 else t.rng.randint(2, 9)
    w = t.bytes(struct.pack('<i', value))
    t.ret = None
    return [w]


# -- stage3_timer_make -----------------------------------------------------------------------------------------------
def stage3_timer_make(t):
    """the timer made with its frames; for one call in four the task cannot be made (0)"""
    n = _next('stage3_timer_make')
    t.shallow = False
    buf = t.buf(0x10)
    c = _Calls(t)
    c.replace(TASK_CREATE, 'ppii', ret=0 if n % 4 == 0 else buf, tag=1)
    t.ret = None
    return [t.rng.getrandbits(32)]
