/* nj_tex2.c: more of Ninja's texture routines: njCalcTextureSize2 (the bytes a texture takes, from its PVR header),
   njTextureClampMode (the clamp bits of the texture word), njGetCurrentTexList, njExitTexture, njReleaseTextureManageNum
   (one manage entry released) and njReLoadTextureLodNumG (a texture loaded again at a level of detail, by its global
   index). The loaders and Kamui are called, not decompiled (nj_texman.c has the manager they work on). */
#include "sdk.h"
#include "nj_texman.h"

/* the routines these call, in other files or not yet ported */
Sint32 njReLoadTextureLodLN(NJS_TEXMANAGE *m, Sint8 *pTexture, Uint32 lod);   /* 8C05A7DC */
void njReleaseTextureAll(void);                                               /* 8C05A668 */
void njInitTextureErrStat(void);                                              /* 8C05D148 (nj_texman.c) */

/* the data (nj_texman.c and nu_texture.c own them; 8C0DA700 to 8C0DA7A0 are the SVQ and image size tables) */
extern NJS_TEXMANAGE *_nj_texmanage;                  /* 8C11EF48 */
extern NJS_TEXERRSTAT _nj_texerr_;                    /* 8C11EF60 */
extern Sint32 _nj_ImageByteSize[];                    /* 8C0DA770: by level */
extern Sint32 _nj_SVQCodeBookSize[];                  /* 8C0DA700 */
extern Sint32 _nj_SVQIndexSize[];                     /* 8C0DA738 */
extern Sint32 _nj_SVQCodeBookSizeMM[];                /* 8C0DA71C */
extern Sint32 _nj_SVQIndexSizeMM[];                   /* 8C0DA754 */

/* 8C03D378: the bytes a texture takes in texture memory, from its PVR header (the texture type word, then the width
   and height as 16-bit words): by the pixel format (the type word's 0xFF00 bits) and the size; 0 for a format it does
   not know. The level is the smaller side's (njGetTextureLevel), which indexes the size tables. */
Uint32 njCalcTextureSize2(NJS_PVRHEADERDATA *pvrh)
{
    Uint32 w = pvrh->nWidth;
    Uint32 h = pvrh->nHeight;
    Uint32 wh = w * h;
    Sint32 lv = njGetTextureLevel(w, h);
    Uint32 type = pvrh->nTextureType & 0xFF00;

    if (type == 0x100 || type == 0xD00 || type == 0x900 || type == 0xB00)
        return wh * 2;
    if (type == 0x200)
        return _nj_ImageByteSize[lv];
    if (type == 0x1200)
        return _nj_ImageByteSize[lv] + 8;
    if (type == 0x1000)
        return _nj_SVQCodeBookSize[lv] + _nj_SVQIndexSize[lv];
    if (type == 0x400)
        return ((_nj_ImageByteSize[lv] + 4) >> 3) + 0x800;
    if (type == 0x1100)
        return _nj_SVQCodeBookSizeMM[lv] + _nj_SVQIndexSizeMM[lv];
    if (type == 0x500)
        return wh >> 1;
    if (type == 0x600)
        return (_nj_ImageByteSize[lv] + 4) >> 2;
    if (type == 0x700)
        return wh;
    if (type == 0x800)
        return (_nj_ImageByteSize[lv] + 4) >> 1;
    if (type == 0x300)
        return (wh >> 2) + 0x800;
    if (type == 0x1300)
        return (wh >> 4) + 0x800;
    if (type == 0x1400)
        return ((_nj_ImageByteSize[lv] + 0x54) >> 5) + 0x800;
    if (type == 0x1500)
        return (wh >> 3) + 0x800;
    if (type == 0x1600)
        return ((_nj_ImageByteSize[lv] + 0x14) >> 4) + 0x800;
    return 0;
}

/* 8C055428: the clamp bits of the current texture's TSP word (bits 15 and 16 are cleared, then mode is or'ed in) */
void njTextureClampMode(Int mode)
{
    nj_tex_state->tsp = (nj_tex_state->tsp & 0xFFFE7FFF) | mode;
}

/* 8C05D078: the current texture list (the texture state's) */
NJS_TEXLIST *njGetCurrentTexList(void)
{
    return nj_tex_state->texlist;
}

/* 8C05D068: all textures released (njReleaseTextureAll) */
void njExitTexture(void)
{
    njReleaseTextureAll();
}

/* 8C05CF8C: the manage entry n (0x18 bytes each) released: njReleaseTextureLN on it */
Sint32 njReleaseTextureManageNum(Sint32 texmng_no)
{
    return njReleaseTextureLN(_nj_texmanage + texmng_no);
}

/* 8C05A898: the texture with global index globalIndex reloaded at level lod (from pTexture): its manage entry is
   looked up (njSearchTexManage); an index not in the manager is an error (texerr 1); the error's global index is
   kept for the caller. Returns what njReLoadTextureLodLN returns, or -1 when not found. */
Sint32 njReLoadTextureLodNumG(Uint32 globalIndex, Sint8 *pTexture, Uint32 lod)
{
    Sint32 r;

    njInitTextureErrStat();
    r = njSearchTexManage(globalIndex);
    if (r < 0) {
        _nj_texerr_.texerr = 1;
        r = -1;
        _nj_texerr_.globalIndex = globalIndex;
    } else {
        r = njReLoadTextureLodLN(_nj_texmanage + r, pTexture, lod);
        if (r < 0)
            _nj_texerr_.globalIndex = globalIndex;
    }
    return r;
}
