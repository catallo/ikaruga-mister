/* sd_c_memblk_xfer.h: the memory block transfers (match/src/sd_c_memblk_xfer.c): the library's start of its handles,
   the transfer, its DMA and CPU paths, the end of a transfer, the server and the destroy-all. The game's callees the
   routines use are declared here (the G2 DMA channel routines are FUN_8c02xxxx in the game, unnamed). */
#ifndef SD_C_MEMBLK_XFER_H
#define SD_C_MEMBLK_XFER_H

#include "sd_c_memblk_queue.h"
#include "sd_c_memblk_cb.h"

/* the game's routines this file calls (names from the game's listing, not in names_sdk.tsv) */
Sint32 FUN_8c05eeac(SdMemBlk *p);                                   /* 8C05EEAC: destroys one handle */
Sint32 sdMemBlkCpuTransfer(SdMemBlk *p, Uint32 src);                /* 8C05ED50: the CPU transfer */
Sint32 FUN_8c02ad48(void *ch, Uint32 dst, Uint32 src, Uint32 n, Uint32 zero, Sint32 one, Sint32 one2,
                    void *cb, void *arg);                           /* 8C02AD48: sets a DMA channel up */
Sint32 FUN_8c02af68(void *ch, Sint32 flag);                         /* 8C02AF68: starts a DMA on a channel */
Sint32 FUN_8c02aad4(void **ch, Sint32 idx);                         /* 8C02AAD4: takes a DMA channel */
Sint32 FUN_8c02aa84(void *ch, Sint32 *busy);                        /* 8C02AA84: whether a channel is busy */
Uint32 FUN_8c02a9f8(void *ch);                                      /* 8C02A9F8: serves a channel's end */
Uint32 syTmrGetCount(void);
Uint32 syTmrCountToMicro(Uint32 count);
void sdSysG2DmaSetSoftInterrupt(Uint32 value);
void sdSysG2DmaGetSoftInterrupt(Uint32 *value);
void sdSysServer(void);

/* the routines of this file */
Sint32 sdMemBlkDestroyAll(void);
Sint32 sdMemBlkInit(SdMemBlk *tbl, Sint32 n, void *log, Sint32 nlog);
Sint32 sdMemBlkSetTransferMode(Sint32 mode);
Sint32 sdMemBlkServer(void);
Sint32 sdMemBlkTransfer(SdMemBlk *p, Uint32 src);
Sint32 sdMemBlkDmaTransfer(SdMemBlk *p, Uint32 off);
void sdMemBlkEndTransferHandller(SdMemBlk *p);
void sd_memblk_dma_fail(void);                                      /* 8C05F21A: counts a DMA start that failed */

#endif
