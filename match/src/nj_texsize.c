/* nj_texsize.c: the size of a texture in the PowerVR's memory (njTextureSizeAddDummy, which nj_texfmt.c's
   njCheckTextureFormatLow calls for a surface's TextureSize), and the five sizes it picks from: a normal texture,
   a palettised one, a VQ one, a VQ one with a palette, and a small VQ one. Each takes the surface and gives its
   size with or without mipmaps (the level of its smaller side comes from njGetTextureLevel in nj_texman.c). */
#include "nj_texsize.h"

extern Sint32 _nj_ImageByteSize[];          /* the size of a texture's image at each mipmap level */
extern Sint32 _nj_SVQCodeBookSize[];        /* the small VQ codebook's size, by level (no mipmaps) */
extern Sint32 _nj_SVQIndexSize[];           /* the small VQ index's size, by level */
extern Sint32 _nj_SVQCodeBookSizeMM[];      /* the same, with mipmaps */
extern Sint32 _nj_SVQIndexSizeMM[];

#define NJ_PIX_PAL4 0x28000000              /* the pixel format of a 4-bit palette */

/* 8C03D18C: the texture's size in bytes, by its format: small VQ (type word's low half 3), else by the surface's
   flags: VQ (0x40000000) or not, palettised (0x8000) or not */
Uint32 njTextureSizeAddDummy(NJS_TEXSURFACE *s)
{
    if ((s->Type & 0xFFFF) == 3) return njTextureSize_SVQ(s);
    if ((s->fSurfaceFlags & NJD_SURFACEFLAGS_VQ) == 0) {
        if ((s->fSurfaceFlags & NJD_SURFACEFLAGS_PALETTIZED) == 0) return njTextureSize_Normal(s);
        return njTextureSize_Palettized(s);
    }
    if ((s->fSurfaceFlags & NJD_SURFACEFLAGS_PALETTIZED) == 0) return njTextureSize_VQ(s);
    return njTextureSize_VQPalette(s);
}

/* 8C03D5DC: a normal texture's size: its width times its height, twice (16 bits a pixel); with mipmaps, the image
   size of its level plus 4 */
Uint32 njTextureSize_Normal(NJS_TEXSURFACE *s)
{
    if (s->fSurfaceFlags & NJD_SURFACEFLAGS_MIPMAPED) {
        Sint32 level = njGetTextureLevel(s->nWidth, s->nHeight);

        return _nj_ImageByteSize[level] + 4;
    }
    return s->nWidth * s->nHeight * 2;
}

/* 8C03D60E: a VQ texture's size: a quarter of its pixels (one byte an index of 2x2), plus 16 for an 8x8 one, plus
   0x800 for the codebook; with mipmaps, the level's image size as its index and codebook */
Uint32 njTextureSize_VQ(NJS_TEXSURFACE *s)
{
    Uint32 size;

    if (s->fSurfaceFlags & NJD_SURFACEFLAGS_MIPMAPED) {
        Sint32 level = njGetTextureLevel(s->nWidth, s->nHeight);

        size = (((Uint32)_nj_ImageByteSize[level] + 4) >> 3) + 10;
    } else {
        size = (s->nWidth * s->nHeight) >> 2;
        if (s->nWidth == 8 && s->nHeight == 8) size += 0x10;
    }
    return size + 0x800;
}

/* 8C03D65C: a palettised texture's size: its pixels (half of them with a 4-bit palette), with mipmaps the level's
   image size halved plus 8 (40 for the 4-bit palette) */
Uint32 njTextureSize_Palettized(NJS_TEXSURFACE *s)
{
    Uint32 size;

    if (s->fSurfaceFlags & NJD_SURFACEFLAGS_MIPMAPED) {
        Sint32 level = njGetTextureLevel(s->nWidth, s->nHeight);

        size = ((Uint32)_nj_ImageByteSize[level] + 4) >> 1;
        if (s->PixelFormat == NJ_PIX_PAL4) size += 0x28;
        else size += 8;
    } else {
        size = s->nWidth * s->nHeight;
    }
    if (s->PixelFormat == NJ_PIX_PAL4) size >>= 1;
    return size;
}

/* 8C03D6A6: a small VQ texture's size: its codebook plus its index, at the level of its size; with mipmaps the
   mipmapped sizes plus 10 */
Uint32 njTextureSize_SVQ(NJS_TEXSURFACE *s)
{
    Sint32 level = njGetTextureLevel(s->nWidth, s->nHeight);

    if (s->fSurfaceFlags & NJD_SURFACEFLAGS_MIPMAPED) {
        return _nj_SVQCodeBookSizeMM[level] + _nj_SVQIndexSizeMM[level] + 10;
    }
    return _nj_SVQCodeBookSize[level] + _nj_SVQIndexSize[level];
}

/* 8C03D704: a VQ texture with a palette: its index (an eighth of its pixels, a sixteenth with the 4-bit palette),
   plus the small padding of its 8x8 (and 16x16 for the 4-bit palette) cases, plus 0x800 for the codebook; with
   mipmaps the level's image size as the index's (plus 0x54 over 32, or 0x14 over 16) */
Uint32 njTextureSize_VQPalette(NJS_TEXSURFACE *s)
{
    Uint32 size;

    if (s->fSurfaceFlags & NJD_SURFACEFLAGS_MIPMAPED) {
        Sint32 level = njGetTextureLevel(s->nWidth, s->nHeight);

        if (s->PixelFormat == NJ_PIX_PAL4) size = ((Uint32)_nj_ImageByteSize[level] + 0x54) >> 5;
        else size = ((Uint32)_nj_ImageByteSize[level] + 0x14) >> 4;
    } else {
        size = s->nWidth * s->nHeight;
        if (s->PixelFormat == NJ_PIX_PAL4) {
            size >>= 4;
            if (s->nWidth == 8 && s->nHeight == 8) size += 0x1C;
            if (s->nWidth == 16 && s->nHeight == 16) size += 0x10;
        } else {
            size >>= 3;
            if (s->nWidth == 8 && s->nHeight == 8) size += 0x18;
        }
    }
    return size + 0x800;
}
