/* nu_texbuf.h: Njutil's texture buffer and palette file loader (match/src/nu_texbuf.c): the buffer's start and size
   (8C13B248, 8C13B24C), and the routines' prototypes. The SDK's NuTexture.h gives the same prototypes. */
#ifndef NU_TEXBUF_H
#define NU_TEXBUF_H

#include "sdk.h"

extern Sint8 *nu_texbuf_base;           /* 8C13B248: the texture buffer's start */
extern Sint32 nu_texbuf_size;           /* 8C13B24C: the texture buffer's size in bytes (whole 2 KB sectors) */

void nuInitTextureBuffer(Sint8 *buf, Int size);
void nuGetTextureBuffer(Sint8 **buf, Int *size);
Sint32 nuLoadPaletteFile(const char *filename, NJS_TEXPALETTE *pl);

#endif
