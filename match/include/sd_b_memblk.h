/* sd_b_memblk.h: the sound library's memory block routines not in sd_memblk.h (Sega's sg_sd2): destroying a handle, and
   the CPU transfer of a block to the sound memory. The handles are SdMemBlk (sd_memblk.h). */
#ifndef SD_B_MEMBLK_H
#define SD_B_MEMBLK_H

#include "sd_memblk.h"

Sint32 sdMemBlkDestroy(SdMemBlk *p);                          /* 8C05EEAC */
Sint32 sdMemBlkCpuTransfer(SdMemBlk *p, Sint32 dst);          /* 8C05ED50 */

/* the transfer's routine (8C0618B8, the CPU copy) and the end of a transfer (sdMemBlkEndTransferHandller, 8C05F234) */
Sint32 FUN_8c0618b8(void *ptr, Sint32 dst, Uint32 sz, void *cb, void *arg);
void sdMemBlkEndTransferHandller(void *arg);

#endif
