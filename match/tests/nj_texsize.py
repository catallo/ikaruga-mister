"""tests for match/src/nj_texsize.c (tools/difftest.py; match/GUIDE.md says how they are written).

njTextureSizeAddDummy takes a texture surface (NJS_TEXSURFACE, built in the test's memory) and gives its size; each of
its five sizes (njTextureSize_Normal, _VQ, _Palettized, _SVQ, _VQPalette) is tested on its own with surfaces of the
kind it is for, and the main routine with a surface of each kind. Everything they call runs as the game's code, in
both runs (njGetTextureLevel and the size tables are the game's). The cases are chosen by the call's number, so each
path of each routine runs within the 25 calls: mipmapped or not, the pixel format (4-bit palette, 8-bit palette, or
neither), the 8x8 and 16x16 sizes that get padding, and the sizes' levels. The surface's other words are junk, and
the flag bits the routine does not test are set at random, so a wrong mask shows."""
import struct

M = 0xFFFFFFFF
MIP, VQ, PAL = 0x80000000, 0x40000000, 0x8000       # NJD_SURFACEFLAGS_MIPMAPED, _VQ, _PALETTIZED
PF4, PF8 = 0x28000000, 0x30000000                    # the pixel formats of a 4-bit and an 8-bit palette
PF_OTHER = 0x8000000                                 # a pixel format that is neither
SIZES = (8, 16, 32, 64, 128, 256, 512, 1024)         # the sizes a texture has (njCheckTextureFormatLow allows these)
SIZES5 = ((8, 8), (16, 16), (8, 16), (16, 8), (32, 32))

SIGS = {}

_SEEN = {}


def _case(name, t, n):
    """the number of this call of the test (the run's seed gives it, so a repeated run takes the same cases)"""
    key = t.rng.getstate()[1][:4]
    seen = _SEEN.setdefault(name, [])
    if key not in seen:
        seen.append(key)
    return seen.index(key) % n


def _surface(t, low, flags, pf, w, h):
    """an NJS_TEXSURFACE (0x20 bytes): Type (its low half is low, its high half a random kind), BitDepth, PixelFormat
    pf, nWidth w, nHeight h, TextureSize (junk), fSurfaceFlags (the bits given, the other bits junk but for
    MIP, VQ and PAL), pSurface (junk); returns its address"""
    typ = (t.rng.getrandbits(16) << 16) | low
    junk = t.rng.getrandbits(32) & ~(MIP | VQ | PAL) & M
    return t.words([typ, 1, pf, w, h, t.rng.getrandbits(32), junk | flags, t.rng.getrandbits(32)])


# ---------------------------------------------------------------- njTextureSizeAddDummy: one kind of surface a call

# (kind, mipmapped, pixel format, width, height), one per call; kind is what its code tests (svq: the Type's low
# half is 3 and the flags are junk; the others by the flags VQ and PAL)
MAIN = (
    ('svq', 0, 0, 8, 8),
    ('svq', 1, 0, 32, 16),
    ('svq', 0, 0, 16, 128),
    ('normal', 0, PF_OTHER, 16, 32),
    ('normal', 1, PF_OTHER, 64, 8),
    ('pal', 0, PF4, 16, 16),
    ('pal', 0, PF8, 32, 8),
    ('pal', 1, PF4, 8, 64),
    ('pal', 1, PF8, 128, 128),
    ('vq', 0, PF_OTHER, 8, 8),
    ('vq', 0, PF_OTHER, 8, 16),
    ('vq', 0, PF_OTHER, 16, 8),
    ('vq', 0, PF_OTHER, 64, 32),
    ('vq', 1, PF_OTHER, 256, 8),
    ('vqpal', 0, PF4, 8, 8),
    ('vqpal', 0, PF4, 16, 16),
    ('vqpal', 0, PF4, 8, 16),
    ('vqpal', 0, PF4, 16, 8),
    ('vqpal', 0, PF4, 512, 256),
    ('vqpal', 0, PF8, 8, 8),
    ('vqpal', 0, PF8, 16, 16),
    ('vqpal', 0, PF8, 64, 16),
    ('vqpal', 1, PF4, 32, 128),
    ('vqpal', 1, PF8, 1024, 8),
    ('svq', 1, 0, 8, 1024),
)


def njTextureSizeAddDummy(t):
    k = _case('njTextureSizeAddDummy', t, 25)
    kind, mip, pf, w, h = MAIN[k]
    if kind == 'svq':
        low = 3
        flags = (MIP if mip else 0) | t.rng.choice((0, VQ, PAL, VQ | PAL))
    else:
        low = 2
        flags = (MIP if mip else 0) | {'normal': 0, 'pal': PAL, 'vq': VQ, 'vqpal': VQ | PAL}[kind]
    _poke_level(t, mip, w, h)
    t.ret = 'r0'
    return [_surface(t, low, flags, pf, w, h)]


# ---------------------------------------------------------------- the five sizes: their own cases

IMAGE_BYTE_SIZE = 0x8C0DA770        # _nj_ImageByteSize: the game's table (every entry a multiple of 4)


def _poke_level(t, mip, w, h):
    """with mipmaps, the table's entry for the texture's level is set to a random value, odd ones too: the game's
    entries are all multiples of 4, so a sum that is one off would otherwise never show"""
    if mip:
        level = min(w, h).bit_length() - 1
        t.poke32(IMAGE_BYTE_SIZE + 4 * level, t.rng.randrange(0, 1 << 24))


def _one(t, mip, pf, w, h, kind=0):
    """a surface of the kind the size is for (its flags: kind, and MIP if mip); the others are junk"""
    t.ret = 'r0'
    _poke_level(t, mip, w, h)
    return [_surface(t, 2, kind | (MIP if mip else 0), pf, w, h)]


def njTextureSize_Normal(t):
    """untwiddled and mipmapped normal textures, with a range of sizes"""
    k = _case('njTextureSize_Normal', t, 25)
    return _one(t, k % 2, 0, SIZES[(3 * k) % 8], SIZES[(5 * k + 1) % 8])


def njTextureSize_VQ(t):
    """VQ textures: 8x8 (the padding), 8 with another side, another with 8, neither, and mipmapped"""
    k = _case('njTextureSize_VQ', t, 25)
    s = SIZES[1 + (k // 5) % 7]
    s2 = SIZES[1 + (3 * k) % 7]
    mip = (k % 5 == 4)
    w, h = ((8, 8), (8, s), (s, 8), (s, s2), (SIZES[(3 * k) % 8], SIZES[(5 * k + 1) % 8]))[k % 5]
    return _one(t, mip, 0, w, h, VQ)


def njTextureSize_Palettized(t):
    """palettised textures: a 4-bit and an 8-bit palette, each untwiddled and mipmapped"""
    k = _case('njTextureSize_Palettized', t, 25)
    pf = (PF4, PF8)[k % 2]
    return _one(t, (k % 4) >= 2, pf, SIZES[(3 * k) % 8], SIZES[(5 * k + 1) % 8], PAL)


def njTextureSize_SVQ(t):
    """small VQ textures, untwiddled and mipmapped, with a range of sizes"""
    k = _case('njTextureSize_SVQ', t, 25)
    t.ret = 'r0'
    return [_surface(t, 3, MIP if k % 2 else 0, 0, SIZES[(3 * k) % 8], SIZES[(5 * k + 1) % 8])]


def njTextureSize_VQPalette(t):
    """VQ textures with a palette: the 5 size pairs (8x8, 16x16, 8x16, 16x8, 32x32) with each pixel format, then
    mipmapped ones of both formats, then untwiddled ones of both formats with a range of sizes"""
    k = _case('njTextureSize_VQPalette', t, 25)
    g, v = k % 5, k // 5
    if g == 0:
        pf, mip, (w, h) = PF4, 0, SIZES5[v % 5]
    elif g == 1:
        pf, mip, (w, h) = PF8, 0, SIZES5[v % 5]
    elif g == 2:
        pf, mip, (w, h) = PF4, 1, (SIZES[(3 * v + 1) % 8], SIZES[(5 * v + 2) % 8])
    elif g == 3:
        pf, mip, (w, h) = PF8, 1, (SIZES[(3 * v + 1) % 8], SIZES[(5 * v + 2) % 8])
    else:
        pf, mip, (w, h) = (PF4 if v % 2 else PF8), 0, (SIZES[(3 * v) % 8], SIZES[(5 * v + 1) % 8])
    return _one(t, mip, pf, w, h, VQ | PAL)
