/* nj_texload.c: a piece of a texture's file data loaded into the texture memory of a manage entry (the nu_texture
   loader calls this for each piece as the file is read). */
#include "nj_texload.h"

/* 8C05CEF0: the piece pTexture[offset..offset+size-1] of the texture of manage entry texmng_no is loaded (the part
   copied by njLoadTexturePart, nj_texman.c); 1. -1 with texerr 1 when the entry has no texture system, or 8 when the
   piece does not fit the texture (njLoadTexturePart's 7). The arguments are the ones the caller passed (the routine
   only reads the first and passes the other three on: its listing has no more of them) */
Sint32 njLoadTexturePartManageNum(Sint32 texmng_no, Sint8 *pTexture, Uint32 offset, Uint32 size)
{
    NJS_TEXMANAGE *m = &_nj_texmanage[texmng_no];

    if (m->texsys == 0) {
        _nj_texerr_.texerr = 1;
        return -1;
    }
    if (njLoadTexturePart(&m->texsys->texsurface, pTexture, offset, size) == 0)
        return 1;
    _nj_texerr_.texerr = 8;
    return -1;
}
