"""tests for match/src/nu_texbuf.c (tools/difftest.py; match/GUIDE.md says how they are written).

nuInitTextureBuffer and nuGetTextureBuffer work on the two globals (8C13B248, 8C13B24C), compared as memory. The
palette loader runs its own code deep; the file read (nuTexFreadAll) and the palette set (njLoadPaletteData) are
recorders (model._Calls) that log their arguments and return what the test chooses."""
from model import _Calls

BUF, SIZE = 0x8C13B248, 0x8C13B24C
NU_TEXFREAD_ALL, NJ_LOAD_PALETTE = 0x8C0706CC, 0x8C05A25E
SIGS = {'nuTexFreadAll': 'ppi>i', 'njLoadPaletteData': 'pp>i'}
NEG1 = 0xFFFFFFFF
SIZES = (0x80000, 0x800, 0x7FF, 0x801, 0x1000, 0x1234, 0x17FF, 0, -1, -0x7FF, -0x800, -0x801, -0x1000, -0x1234)


def nuInitTextureBuffer(t):
    """the size's sign and its rounding: the case number takes each of SIZES in turn"""
    k = t.rng.randrange(len(SIZES) * 2)
    size = SIZES[k % len(SIZES)]
    t.poke32(BUF, t.rng.getrandbits(32))
    t.poke32(SIZE, t.rng.getrandbits(32))
    return [t.buf(0x10), size & 0xFFFFFFFF]


def nuGetTextureBuffer(t):
    """the two pointers given: written with the globals (set by the test)"""
    t.poke32(BUF, t.rng.getrandbits(32))
    t.poke32(SIZE, t.rng.getrandbits(32))
    t.ret = None
    return [t.buf(4), t.buf(4)]


def nuLoadPaletteFile(t):
    """the file read failed (-1), gave 0 (not an error: the palette is still set), or ok (1); the palette set's result is
    whatever it gives back"""
    k = t.rng.randrange(6)
    t.poke32(BUF, t.bytes(bytes(0x40)))
    t.poke32(SIZE, t.rng.choice((0x800, 0x1000, 0x2000, 0)))
    c = _Calls(t)
    c.replace(NU_TEXFREAD_ALL, SIGS['nuTexFreadAll'], ret=NEG1 if k % 3 == 0 else (0 if k % 3 == 1 else 1))
    c.replace(NJ_LOAD_PALETTE, SIGS['njLoadPaletteData'], ret=NEG1 if k % 2 else 1)
    t.ret = 'r0'
    return [t.bytes(b'PALETTE.PAL\0'), t.buf(0x20)]
