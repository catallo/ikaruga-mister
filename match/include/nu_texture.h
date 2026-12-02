/* nu_texture.h: Sega's Njutil texture loaders (match/src/nu_texture.c), and what they use that sdk.h does not
   give: NuTexture.h's types and prototypes (that header is not included: sdk.h takes only Ninja.h) */
#ifndef NU_TEXTURE_H
#define NU_TEXTURE_H

#include "sdk.h"

/* NuTexture.h: the PVM's chunks, as the loader reads them */
typedef struct {                /* 12 bytes: the PVMH chunk, at the start of a PVM file */
    Uint32 chunk;               /* 'HMVP' */
    Sint32 nextptr;
    Uint16 pvmstatus;           /* which fields each entry has (NUD_PVMH_PS_* bits) */
    Sint16 entrycount;
} NUS_PVM_PVMH_HEAD;

typedef struct {                /* 16 bytes: a PVRT chunk, with its texture's header */
    Sint32 chunk;               /* 'TRVP' */
    Sint32 nextptr;
    NJS_PVRHEADERDATA data;
} NUS_PVR_PVRT_HEAD;

typedef struct {                /* 12 bytes: a PVPL chunk, a palette's header */
    Sint32 nextptr;
    Uint16 mode;
    Sint16 bank;
    Sint16 entryoffset;
    Sint16 entrycount;
} NUS_PALETTE_HEADR;

/* the work buffer the PVM loader walks: its start and its position (8C13B250, 8C13B254) */
extern Sint8 *nu_work_base;
extern Sint8 *nu_work_pos;

/* the routines (match/src/nu_texture.c) */
Sint32 nuLoadTextureLN(NJS_TEXLIST *texlist, Sint32 n);
Sint32 nuLoadFileTexture(NJS_TEXLIST *texlist, Sint32 n);
Sint32 nuLoadMemoryTexture(NJS_TEXLIST *texlist, Sint32 n);
Sint32 nuLoadSurfaceTexture(NJS_TEXLIST *texlist, Sint32 n);
Sint32 nuLoadSysAreaTexture(NJS_TEXLIST *texlist, Sint32 n);
Sint32 nuLoadTexture(NJS_TEXLIST *texlist);
Sint32 nuLoadTextureNum(Uint32 n);
void nu_work_set(Sint8 *p);
Sint8 *nu_work_alloc(Sint32 n);
void nu_work_seek(Sint32 n, Uint32 mode);
void nu_copy2(Uint8 *dst, const Uint8 *src);
void nu_copy4(Uint8 *dst, const Uint8 *src);
void nuSetTexListToPvmM(NJS_TEXLIST *texlist, Sint32 size, NUS_PVM_PVMH_HEAD *pvmh);
Sint32 nu_pvm_size(Uint32 flags);
void nuSearchPvrChunkM(void);
Sint32 nuLoadTexturePvmMemory(Sint8 *pTexture, NJS_TEXLIST *texlist);

/* the SDK's own, not in the headers sdk.h includes */
void nuGetTextureBuffer(Sint8 **buf, Int *size);
void njSetPaletteBank(Uint32 bank);
NJS_TEXLIST *njGetCurrentTexList(void);

#endif
