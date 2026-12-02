"""tests for match/src/text.c (tools/difftest.py; match/GUIDE.md says how they are written)"""
import struct

from sprite2d import DRAW_CALLS, _angle, _pos, _record     # text_draw is tested as sprite_draw_pos is

COLOR_A, COLOR_B = 0x8C0DD998, 0x8C0DD99C

# the compiler's unsigned-to-float fix-ups (add 2**32 when the top bit is set) that cannot run: text_draw converts
# (c & 0xF) and (c >> 4), which are never 2**31 or more; text_printf's va_list pointer is moved on by 8 when the
# stack pointer plus 28 is not 4-aligned, and the game's stack is always 4-aligned (its pushes and frames are words)
UNREACHED = {
    'text_draw': 'its unsigned-to-float fix-ups (8C07C9F6, 8C07CA12) need a value of 2**31 or more, and (c & 0xF) '
                 'and (c >> 4) are never that',
    'text_printf': 'the stack pointer is always 4-aligned (the game pushes and reserves words only), so the '
                   'va_list adjustment at 8C07CBBC never runs',
}


def text_step_side(t):
    return [_pos(t), _angle(t), t.buf(8), t.buf(8)]


def text_step(t):
    return text_step_side(t)


def text_step_side_scaled(t):
    return text_step_side(t)


def text_step_scaled(t):
    return text_step_side(t)


def text_draw(t):
    """deep, with the drawing routines replaced by recorders (sprite2d.py), so that every vertex is compared;
    every flag text_draw reads; strings of 0 to 26 characters with spaces (not drawn) among them"""
    r = t.rng
    _record(t, DRAW_CALLS)
    t.poke32(COLOR_A, r.getrandbits(32))
    t.poke32(COLOR_B, r.getrandbits(32))
    flags = r.choice((0, 2)) | r.randrange(3) << 8 | r.randrange(3) << 10 | r.randrange(4) << 24 | \
        r.choice((0, 0x4000000)) | r.choice((0, 0x800000)) | r.randrange(0x40) << 16 | r.randrange(4) << 28 | \
        r.choice((0, 0x80000000, 0x40000000, 0x1000))
    s = bytes(r.choice((0x20, r.randrange(0x20, 0x80), r.randrange(0x21, 0x80))) for _ in range(r.randrange(25)))
    if r.randrange(5) == 0:         # characters outside the font, as the game would take them
        s += bytes((r.randrange(1, 0x20), r.randrange(0x80, 0x100)))
    return [flags, t.bytes(s + b'\0'), _pos(t), _angle(t)]


def side_pos(t):
    return [t.rng.choice((0, 1, 2, 0x100, 0x101, 0xFF)), t.buf(8), t.f(-320.0, 640.0), t.f(-240.0, 480.0)]


def text_printf(t):
    """deep: the C library's vsprintf and text_draw are run, with the drawing routines replaced by recorders, so
    that the place the text is drawn at shows in the vertices. The format and its values are on the stack, as
    the callers leave them."""
    r = t.rng
    _record(t, DRAW_CALLS)
    fmt, vals = r.choice(((b'%d %s', None), (b'TIME %2d', [r.randrange(100)]), (b'Ver %s', None),
                          (b'%x%c', [r.getrandbits(32), r.randrange(0x21, 0x7F)]), (b'', []), (b'  A  ', [])))
    if vals is None:
        vals = ([r.randrange(-99999, 99999) & 0xFFFFFFFF] if b'%d' in fmt else []) + [t.bytes(b'1.002.004\0')]
    return [t.f(0.0, 30.0), t.f(0.0, 40.0), 0, 0, 0, 0, t.bytes(fmt + b'\0')] + vals
