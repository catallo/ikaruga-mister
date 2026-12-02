/* nu_texbuf.c: Njutil's texture buffer (nuInitTextureBuffer keeps its start and its size, rounded down to whole
   2 KB sectors; nuGetTextureBuffer gives them back) and the palette file loader (nuLoadPaletteFile: the file read
   into the texture buffer, then the palette set from it) */
#include "nu_texture.h"
#include "nu_texfile.h"

Sint8 *nu_texbuf_base;                      /* 8C13B248: the texture buffer's start */
Sint32 nu_texbuf_size;                      /* 8C13B24C: the texture buffer's size, in whole sectors' bytes */

/* 8C06EC58: the texture buffer is buf, of size bytes: a negative size is taken as 0, a positive one is rounded
   down to whole 2 KB sectors (a negative one rounds towards zero) */
void nuInitTextureBuffer(Sint8 *buf, Int size)
{
    nu_texbuf_base = buf;
    if (size < 0) size += 0x7FF;
    nu_texbuf_size = (size >> 11) << 11;
}

/* 8C06EC74: the texture buffer's start and size, to the two pointers given */
void nuGetTextureBuffer(Sint8 **buf, Int *size)
{
    *size = nu_texbuf_size;
    *buf = nu_texbuf_base;
}

/* 8C06EC8C: a palette file read whole into the texture buffer, and the palette set from it into pl; -1 when the
   file cannot be read, else njLoadPaletteData's result */
Sint32 nuLoadPaletteFile(const char *filename, NJS_TEXPALETTE *pl)
{
    Sint8 *buf;
    Int size;

    nuGetTextureBuffer(&buf, &size);
    if (nuTexFreadAll(filename, buf, size) < 0) return -1;
    return njLoadPaletteData(buf, pl);
}
