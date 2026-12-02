/* nj_texman.h: Ninja's texture manager and palettes (match/src/nj_texman.c, tests in match/tests/nj_texman.py).
   The state the texture words are kept in (8C11ECC8 points to it), and the structs the SDK's headers do not give */
#ifndef NJ_TEXMAN_H
#define NJ_TEXMAN_H

#include "sdk.h"

/* the texture state: the current texture list (njSetTexture), and the PVR's texture words as Ninja keeps them
   (njSetTextureNum writes them). Only the fields the texture manager reads or writes are named. */
typedef struct {
    Uint32 unk_00, unk_04;
    Uint32 tsp;                 /* +8: the TSP word's low six bits (njSetTextureNum) */
    Uint32 tcw;                 /* +0xC: the texture control word (njSetTextureNum) */
    Uint32 unk_10, unk_14, unk_18;
    Sint32 unk_1c;              /* +0x1C: set to -1 when a texture system is freed (njReleaseTextureLN) */
    Uint32 unk_20, unk_24;
    NJS_TEXLIST *texlist;       /* +0x28: the current texture list (njSetTexture, njGetCurrentTexList) */
} NJ_TEXSTATE;

extern NJ_TEXSTATE *nj_tex_state;   /* 8C11ECC8 */

/* the routines of nj_texman.c that the others (and the SDK's header) do not declare, in address order */
Sint32 njCheckAttrGlobalIndex(NJS_TEXLIST *texlist, Uint32 n, Uint32 *globalIndex, Uint32 *bank);
Sint32 njGetTextureLevel(Uint32 w, Uint32 h);
Sint32 njReleaseTextureLN(NJS_TEXMANAGE *m);
Uint32 ConvertUVnum(Uint32 n);
Sint8 *nj_upper_str(Sint8 *p);
Sint32 njSearchTexManage(Uint32 globalIndex);
void njFreeTexManage(NJS_TEXMANAGE *m);
Sint32 njSearchTexManageBank(Uint32 globalIndex, Uint32 bank);
Sint32 njConvertSmallVQToMem(NJS_TEXSURFACE *s, Sint8 *pTexture, Uint32 offset, Uint32 size);
Sint32 njLoadTexturePart(NJS_TEXSURFACE *s, Sint8 *pTexture, Uint32 offset, Uint32 size);
Sint32 njCreateTextureSurface(NJS_TEXSURFACE *s, Uint32 width, Uint32 height, Uint32 type);
Sint32 njSearchTextureManageNum(Uint32 globalIndex, Uint32 bank, Uint32 nTextureType, Sint32 *texmng_no);
Sint32 njSetTextureManageNum(Uint32 globalIndex, Uint32 bank, NJS_PVRHEADERDATA *pvrh);
Sint32 njInitTexManage(NJS_TEXMANAGE *m, Sint32 n);
Sint32 njInitTexSystem(NJS_TEXSYSTEM *s, Sint32 n);

#endif
