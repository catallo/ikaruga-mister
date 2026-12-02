/* nu_texreq.h: Njutil's texture requests (match/src/nu_texreq.c): nuLoadTextureReq loads a texlist one texture per
   call, through states (the table nu_texreq_tab, indexed by nu_texreq_mode), and the globals they keep. Their names
   are Ghidra's for the game's own variables, given what the code does with them (match/names/nu_texreq.tsv). */
#ifndef NU_TEXREQ_H
#define NU_TEXREQ_H

#include "nu_texture.h"

/* NjTexture.h does not declare it: the part loader of a manage entry's surface (njTexLoadLow_) */
Sint32 njLoadTexturePart(NJS_TEXSURFACE *texsurface, Sint8 *pTexture, Uint32 offset, Uint32 size);

/* the request's globals (8C13B258 to 8C13B294: the request's own; 8C0DAAE0 to 8C0DAB10: the loader's) */
extern Sint32 nu_texreq_mode;           /* 8C13B258: the state: 0 idle, 1 start, 2 file open ... 9 load wait for DMA */
extern Sint32 nu_texreq_index;          /* 8C13B25C: the texture nuLoadTextureReq is at, in its list */
extern GDFS nu_texreq_fd;               /* 8C13B260: the texture file's handle (0: none) */
extern NJS_PVRHEADERDATA nu_texreq_pvrh;  /* 8C13B264: the texture's header, read from the file or the memory */
extern Sint32 nu_texreq_sectors;        /* 8C13B26C: the file's size in sectors */
extern Sint32 nu_texreq_chunk;          /* 8C13B270: the sectors one read asks for (the buffer's, whole sectors) */
extern Sint32 nu_texreq_left;           /* 8C13B274: the sectors still to read */
extern Uint32 nu_texreq_size;           /* 8C13B278: the bytes of the texture to load now */
extern Sint8 *nu_texreq_p;              /* 8C13B27C: where the texture's data is (in the buffer, or in memory) */
extern Sint32 nu_texreq_dma_try;        /* 8C13B280: the DMA checks so far (LoadWaitDma gives up after 10) */
extern Sint32 nu_texreq_stat_try;       /* 8C13B284: the status checks so far (ReadWait gives up after 1000) */
extern Sint8 *nu_texreq_buf;            /* 8C13B288: the texture buffer (nuGetTextureBuffer) */
extern Int nu_texreq_bufsize;          /* 8C13B28C: its size in bytes */
extern Sint32 (*nu_texreq_fn)(void);    /* 8C13B290: the state function called last */
extern Sint32 nu_texreq_ret;            /* 8C13B294: what nuLoadTextureReqLN gave last */
extern Sint32 nu_texreq_more;           /* 8C0DAAE0: 1 while the state loop goes on (0 gives control back) */
extern Sint32 nu_texreq_keep;           /* 8C0DAAE4: the value that keeps the loop going (1) */
extern Sint32 nu_texreq_halt;           /* 8C0DAAE8: the value that stops it (0) */
extern Sint32 nu_texreq_mem;            /* 8C0DAAEC: 1 when the texture is in memory (nothing to close) */
extern NJS_TEXLIST *nu_texreq_list;     /* 8C0DAAF4: the list being loaded */
extern NJS_TEXNAME *nu_texreq_tex;      /* 8C0DAAF8: its texture name (the texture's entry in the list) */
extern Sint32 nu_texreq_n;              /* 8C0DAAFC: its number in the list */
extern Sint32 nu_texreq_mng;            /* 8C0DAB00: its texture manage entry (njEntryTextureManageNum) */
extern Uint32 nu_texreq_gi;             /* 8C0DAB04: its global index (-1 until one is given) */
extern Uint32 nu_texreq_bank;           /* 8C0DAB08: its bank */
extern Uint32 nu_texreq_offset;         /* 8C0DAB0C: the bytes of the texture loaded so far */
extern Sint32 (*nu_texreq_tab[10])(void);   /* 8C0DAB10: the state functions by mode (entry 0 is empty) */

/* the routines (match/src/nu_texreq.c) */
Sint32 nuLoadTextureReq(NJS_TEXLIST *texlist);
Sint32 nuLoadTextureReqLN(NJS_TEXLIST *texlist, Sint32 n);
Sint32 nuLoadTextureReqStart(void);
Sint32 nuLoadTextureReqFileOpen(void);
Sint32 nuLoadTextureReqFileRead(void);
Sint32 nuLoadTextureReqFileReadWait(void);
Sint32 nuLoadTextureReqFileHeader(void);
Sint32 nuLoadTextureReqMemoryHeader(void);
Sint32 nuLoadTextureReqGetSurface(void);
Sint32 nuLoadTextureReqLoad(void);
Sint32 nuLoadTextureReqLoadWaitDma(void);
Sint32 nuGetLoadTextureReqMode(void);
Sint32 nuLoadTextureReqStop(void);

#endif
