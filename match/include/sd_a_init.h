/* sd_a_init.h: the start of the sound driver (sdDrvInit, 8C05DF8C) and the library routines it calls that have no
   header of their own (the SDK's sg_sd.h gives the public ones only). */
#ifndef SD_A_INIT_H
#define SD_A_INIT_H

#include "sd_memblk.h"
#include "sd_a_arm7.h"
#include "sd_a_drv.h"

#define SD_DRV_MAGIC      0x56524453u   /* the driver image's first word, bytes 'V' 'R' 'D' 'S' */
#define SD_MEMBLK_SYNC    0xFFFFFFFFu   /* the callback value that sg_sd.h's SDD_MEMBLK_SYNC_FUNC gives */

Sint32 sdDrvInit(SdMemBlk *handle);

/* the library's routines used here (sdSndMemClear is 8C06405C; the others are named in the names files) */
Sint32 sdSndMemClear(Uint32 addr, Uint32 sz);
Sint32 sdMemBlkTransfer(SdMemBlk *handle, Sint32 dst_adr);
Sint32 sdMemBlkGetUserSetPtr(SdMemBlk *handle, void **ptr);
Sint32 sdMemBlkGetUserSetCallback(SdMemBlk *handle, void **cb, void **arg);
void FUN_8c05f2fc(SdMemBlk *handle);
Uint32 FUN_8c064170(Uint32 aica_off, void *dst);

#endif
