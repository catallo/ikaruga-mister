/* sd_a_drv.h: the sound driver's state and its queries (sg_sd2's sdDrv* routines): the driver flag, the state's
   driver pointers, and the routines the driver's start-up and status calls share. */
#ifndef SD_A_DRV_H
#define SD_A_DRV_H

#include "sdk.h"

/* offsets in sd_state (sd_memblk.h's SdState), as the driver's routines reach them */
#define SD_STATE_DRV_8C   0x8C      /* a pointer: the driver's work, whose +0xD8 word sdDrvInit waits for ('EXEC') */
#define SD_STATE_DRV_98   0x98      /* a pointer: the driver's exec counter block; its +0x18 is read by sdDrvGetExecCounter */

#define SD_DRV_EXEC_DONE  0x43455845u   /* 'EXEC': the value of the driver's word sdDrvInit waits for */
#define SD_DRV_COUNT_BUSY 0x44504D44u   /* 'DPMD': the exec counter's value while the driver is busy */

extern Sint32 DAT_8c12e42c;     /* 8C12E42C: 1 once sdDrvInit has started the driver (sd2_sys.h's name for it) */

Sint32 sdDrvGetExecCounter(Uint32 *count);
Sint32 sdDrvGetInfo(void);
Sint32 sdDrvCheckExecute(void);

/* Sega's reads of the AICA's RAM (the game's helpers, not in these files): the 4 bytes (word) or the byte at an
   offset into dst; FUN_8c064170 is a word read, FUN_8c0641c0 a byte read, FUN_8c06409c a word read (dst in r5) */
Uint32 FUN_8c064170(Uint32 aica_off, void *dst);
Uint32 FUN_8c0641c0(Uint32 aica_off, void *dst);
Uint32 FUN_8c06409c(Uint32 aica_off, void *dst);

#endif
