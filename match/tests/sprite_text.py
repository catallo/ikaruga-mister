"""tests for match/src/sprite_text.c (tools/difftest.py; match/GUIDE.md says how they are written). sprite_draw_pos is
noted with its arguments (its position's three floats, 12 bytes: the flags leave its scale out); the strings are built
of digits, capitals, [, I, spaces and other characters."""

SIGS = {'sprite_draw_pos': 'iib12i'}

DIGITS = b'0123456789 /:-AZ.'
LETTERS = b'ABCIJKLMZ[I0129 :@`{ '


def _args(t, alphabet):
    """flags (bit 1 clear: no scale read), the position's floats, and a string of the alphabet's characters, 0 to 6
    long, some empty"""
    flags = t.u32(0, 0xFFFFFFFF) & ~2
    pos = t.floats(3, -300, 300)
    n = t.u32(0, 6)
    text = bytes(alphabet[t.u32(0, len(alphabet) - 1)] for _ in range(n)) + b'\0'
    return [flags, pos, t.bytes(text)]


def sprite_digits_draw(t):
    t.shallow = True
    t.ret = None
    return _args(t, DIGITS)


def sprite_text_draw(t):
    t.shallow = True
    t.ret = None
    return _args(t, LETTERS)
