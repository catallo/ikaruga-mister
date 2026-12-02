/* nj_texsize.h: the size of a texture in the PowerVR's memory, by its surface (match/src/nj_texsize.c, tests in
   match/tests/nj_texsize.py). njTextureSizeAddDummy is the one nj_texfmt.c calls; the others are its five sizes. */
#ifndef NJ_TEXSIZE_H
#define NJ_TEXSIZE_H

#include "sdk.h"
#include "nj_texman.h"

Uint32 njTextureSizeAddDummy(NJS_TEXSURFACE *s);    /* 8C03D18C: the texture's size in bytes, by its format */
Uint32 njTextureSize_Normal(NJS_TEXSURFACE *s);     /* 8C03D5DC: an untwiddled or twiddled texture (no VQ, no palette) */
Uint32 njTextureSize_VQ(NJS_TEXSURFACE *s);         /* 8C03D60E: a VQ texture */
Uint32 njTextureSize_Palettized(NJS_TEXSURFACE *s); /* 8C03D65C: a palettised texture (4 or 8 bits) */
Uint32 njTextureSize_SVQ(NJS_TEXSURFACE *s);        /* 8C03D6A6: a small VQ texture (its codebook and index) */
Uint32 njTextureSize_VQPalette(NJS_TEXSURFACE *s);  /* 8C03D704: a VQ texture with a palette */

#endif
