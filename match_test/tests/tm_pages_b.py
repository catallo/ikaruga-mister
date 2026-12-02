"""tests for match_test/src/tm_pages_b.c (tools/difftest.py with IKA_PROG=test; match/GUIDE.md says how they are written)."""
from model import _Calls

# the stack pointer is always 4-aligned (the game pushes and reserves words only), so the va_list adjustment at
# 8C04F5AE to 8C04F5B4 (the misaligned case) never runs
UNREACHED = {
    'tm_text_draw': 'the two fix-ups that add 2**32 to a negative float (8C04F3B8 to 8C04F3BE, 8C04F3D4 to 8C04F3D8) never run: '
                    'the values converted are (c - 32) & 15 and (c - 32) >> 4 (logical), never negative',
    'tm_menu_init': 'the backup check fails (FUN_8c048adc returns -1) into the game\'s own infinite loop (8C04EFA6, a branch to itself) after the two messages: the test cannot run that loop to its end, so the path (8C04EF70 to 8C04EFA8) is not run', 
    'tm_text_printf': 'the stack pointer is always 4-aligned (the game pushes and reserves words only), so the '
                      'va_list adjustment at 8C04F5AE never runs',
}

SIGS = {'njSetTextureNumG': 'i', 'njDrawTexture2DExStart': 'i', 'njDrawTexture2DExSetData': 'b96i', 'njDrawTexture2DExEnd': '', 'tm_text_draw': 'ipb12i', 'FUN_8c04e1ec': 'p>i', 'FUN_8c04e378': 'p>i', 'FUN_8c04e5dc': 'p>i', 'FUN_8c04e860': 'p>i',
        'FUN_8c04ecc8': 'p>i', 'FUN_8c048d90': '', 'nuLoadPaletteFile': 'pp>i', 'njSetPaletteMode': 'i', 'njSetPaletteData': 'iip',
        'njSetTextureName': 'ppii', 'nuLoadTexture': 'p>i',
        'syMalloc': 'i>p', 'syMemSet': 'pii', 'tm_fonts_load': '', 'FUN_8c04fa74': '', 'FUN_8c048d5e': '',
        'njStartDraw': '', 'njRender': '', 'tm_text_printf': 'ffp'}


def tm_call_then_zero(t):
    t.ret = 'r0'
    return []


def tm_page_call(t):
    # the page routines are the menu's screens: drawn text and pads; shallow (their calls noted)
    t.shallow = True
    t.ret = 'r0'
    page = t.rng.randrange(5)
    t.poke8(0x8C0BA6D8, page)
    t.poke8(0x8C0BA6D9, 0)
    return []


def tm_text_draw(t):
    """deep: the directions' routine and the sines run; the drawing calls are replaced by recorders (their vertices
    compared). Strings of 0 to 12 characters (the recorder's log holds 14 calls), some outside the font (below 32,
    above 127) among them; the scale bits (16 to 19) and the other bits of flags at random"""
    c = _Calls(t)
    c.replace(0x8C03EE0C, 'i', 0)                   # njSetTextureNumG
    c.replace(0x8C03E124, 'i', 0)                   # njDrawTexture2DExStart
    c.replace(0x8C03E178, 'b96i', 0)                # njDrawTexture2DExSetData: the four corners
    c.replace(0x8C03E152, '', 0)                    # njDrawTexture2DExEnd
    r = t.rng
    flags = r.getrandbits(32) & ~2                  # bit 1 selects a table entry that is not a routine
    n = r.randrange(13)
    s = bytes(r.choice((r.randrange(0x20, 0x80), r.randrange(0x20, 0x80), 0x20, r.randrange(1, 0x20),
                        r.randrange(0x80, 0x100))) for _ in range(n))
    return [(flags & 0xFFF0FFFF) | (r.randrange(16) << 16), t.bytes(s + b'\0'), t.floats(3, -320.0, 320.0),
            r.getrandbits(32)]


def tm_text_printf(t):
    """deep: the C library's vsprintf is run; tm_text_draw is shallow (noted, its arguments compared). The format and
    its values are on the stack, as the callers leave them."""
    r = t.rng
    fmt, vals = r.choice(((b'%d %s', None), (b'TIME %2d', [r.randrange(100)]), (b'Ver %s', None),
                          (b'%x%c', [r.getrandbits(32), r.randrange(0x21, 0x7F)]), (b'', []), (b'  A  ', [])))
    if vals is None:
        vals = ([r.randrange(-99999, 99999) & 0xFFFFFFFF] if b'%d' in fmt else []) + [t.bytes(b'1.002.004\0')]
    c = _Calls(t)
    c.replace(0x8C04F294, 'ipb12i', 0)              # tm_text_draw: its arguments (the position's three floats) compared
    return [t.f(0.0, 30.0), t.f(0.0, 40.0), 0, 0, 0, 0, t.bytes(fmt + b'\0')] + vals


def tm_fonts_load(t):
    """shallow: the palette and texture calls (the drivers and the files) are noted; syMalloc and syFree are run"""
    t.shallow = True
    t.ret = None
    return []


def tm_menu_init(t):
    """shallow: the calls (the palettes, the files, the drawing and the blocks) are noted, with their arguments; the
    backup check (FUN_8c048adc) and the check after it are replaced by recorders with the values the test chooses
    (not -1: that path loops for ever)"""
    t.shallow = True
    t.ret = 'r0'
    for a in range(4):                              # the flags were zero in the image: junk, so their clearing shows
        t.poke8(0x8C0BA6E8 + a, t.rng.randrange(1, 256))
        t.poke8(0x8C0BA6EC + a, t.rng.randrange(1, 256))
    c = _Calls(t)
    c.replace(0x8C048ADC, 'ip>i', ret=t.rng.choice((0, 1, 2, 3)))
    c.replace(0x8C04F648, '>i', ret=t.rng.choice((0, 1, 0x7FFFFFFF, 0xFFFFFFFF)))
    return []
