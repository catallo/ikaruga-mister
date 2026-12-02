"""tests for match/src/rank_text.c (tools/difftest.py; match/GUIDE.md says how they are written). sprite_draw_pos is
noted with its arguments (its position's three floats, 12 bytes: the flags leave its scale out); the strings are built
of digits, capitals, [, I, spaces and other characters, as sprite_text's test has them."""

SIGS = {'sprite_draw_pos': 'iib12i'}

LETTERS = b'ABCIJKLMZ[I0129 :@`{ '


def rank_text_draw(t):
    """flags (bit 1 clear: no scale read), the place, and a string of 0 to 6 characters from the alphabet, some empty"""
    t.shallow = True
    t.ret = None
    flags = t.u32(0, 0xFFFFFFFF) & ~2
    pos = t.floats(3, -300, 300)
    n = t.u32(0, 6)
    text = bytes(LETTERS[t.u32(0, len(LETTERS) - 1)] for _ in range(n)) + b'\0'
    return [flags, pos, t.bytes(text)]
