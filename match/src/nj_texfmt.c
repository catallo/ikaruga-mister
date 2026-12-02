/* nj_texfmt.c: Ninja's texture format and header: njCheckTextureFormatLow (a surface's type, pixel format, size and
   flags from a format word and its width and height; its texture size from njTextureSizeAddDummy) and
   njLoadPvrHeader (a texture's PVR header from its chunks: GBIX gives the global index, PVRT the header) */
#include "sdk.h"

Uint32 njTextureSizeAddDummy(NJS_TEXSURFACE *s);    /* 8C03D18C: the texture's size in bytes, by its format */

#define NJ_PVR_PVRT 0x54525650      /* 'PVRT': the texture's header chunk */
#define NJ_PVR_GBIX 0x58494247      /* 'GBIX': a global index chunk */

/* 8C05C6A8: the texture at pTexture: its chunks are walked (GBIX: the global index into globalIndex, when given
   (-1 first); PVRT: its 8 bytes of header into pvrh, and the walk ends past its data). Returns the position after
   the PVRT chunk, or 0 with texerr 4 when a chunk is none of those */
Sint8 *njLoadPvrHeader(NJS_PVRHEADERDATA *pvrh, Uint32 *globalIndex, Sint8 *pTexture)
{
    Uint32 *p = (Uint32 *)pTexture;
    Uint32 tag;

    if (globalIndex != 0) *globalIndex = (Uint32)-1;
    do {
        tag = *p;
        if (tag == NJ_PVR_PVRT) {
            syMemCopy(pvrh, p + 2, 8);
            p += 4;
        } else if (tag == NJ_PVR_GBIX) {
            Uint32 size = p[1];

            if (globalIndex != 0) *globalIndex = p[2];
            p = (Uint32 *)((Sint8 *)(p + 2) + (size & 0xFFFFFFFC));
        } else {
            _nj_texerr_.texerr = 4;
            return 0;
        }
    } while (tag != NJ_PVR_PVRT);
    return (Sint8 *)p;
}

/* 8C03CE30: a surface's format from the format word type: its kind (the high byte) and pixel format (the low byte),
   and its width and height (the sizes' codes go into its flags). Returns 4 when the pixel format, a size or the
   pair of sizes is not one the kind allows, else 0. The surface's Type, BitDepth, PixelFormat (not for a bad
   pixel format), sizes, flags and TextureSize (from njTextureSizeAddDummy) are set. */
Sint32 njCheckTextureFormatLow(NJS_TEXSURFACE *s, Uint32 width, Uint32 height, Uint32 type)
{
    Uint32 fmt = type & 0xFF;
    Uint32 kind = type & 0xFF00;
    Uint32 sizes = 0;
    Uint32 flags = 0;
    Sint32 err = 0;
    Sint32 c;

    s->Type = type << 16;
    if (kind == 0x1000 || kind == 0x1100) s->Type |= 3;
    else s->Type |= 2;
    s->BitDepth = 1;

    if (kind == 0x500 || kind == 0x600 || kind == 0x1300 || kind == 0x1400) {
        s->PixelFormat = 0x28000000;
    } else if (kind == 0x700 || kind == 0x800 || kind == 0x1500 || kind == 0x1600) {
        s->PixelFormat = 0x30000000;
    } else if (fmt == 0) {
        s->PixelFormat = 0;
    } else if (fmt == 1) {
        s->PixelFormat = 0x8000000;
    } else if (fmt == 2) {
        s->PixelFormat = 0x10000000;
    } else if (fmt == 3) {
        s->PixelFormat = 0x18000000;
    } else if (fmt == 4) {
        s->PixelFormat = 0x20000000;
    } else {
        err = 4;
    }

    s->nWidth = width;
    s->nHeight = height;
    /* the size's code: 8 is 0, 0x10 is 1 ... 0x400 is 7; none of them is an error. The width's is in bits 3 to 5. */
    for (c = 0; c < 8 && width != (8u << c); c++) ;
    if (c == 8) err = 4;
    else sizes |= (Uint32)c << 3;
    for (c = 0; c < 8 && height != (8u << c); c++) ;
    if (c == 8) err = 4;
    else sizes |= (Uint32)c;

    if (kind != 0x900 && kind != 0xb00 && kind != 0xd00 && kind != 0x500 && kind != 0x700 && width != height) {
        err = 4;
    }

    if (kind == 0x200 || kind == 0x1200 || kind == 0x400 || kind == 0x1100 || kind == 0x600 || kind == 0x800 ||
        kind == 0x1400 || kind == 0x1600) {
        flags |= 0x80000000;
    }
    if (kind == 0xb00 || kind == 0x900) flags |= 0x4000000;
    if (kind == 0x300 || kind == 0x400 || kind == 0x1000 || kind == 0x1100 || kind == 0x1300 || kind == 0x1500 ||
        kind == 0x1400 || kind == 0x1600) {
        flags |= 0x40000000;
    }
    if (kind == 0xb00) flags |= 0x2000000;
    if (kind == 0x500 || kind == 0x600 || kind == 0x700 || kind == 0x800 || kind == 0x1300 || kind == 0x1500 ||
        kind == 0x1400 || kind == 0x1600) {
        flags |= 0x8000;
    }
    s->fSurfaceFlags = flags | sizes;
    s->TextureSize = njTextureSizeAddDummy(s);
    return err;
}
