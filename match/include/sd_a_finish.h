/* sd_a_finish.h: the sound driver's finish (sdDrvFinish, 8C05DC84, Sega's sg_sd2): the library's routines it calls that
   have no header of their own, and the host command it sends ('SEGA', at 8C12E350). */
#ifndef SD_A_FINISH_H
#define SD_A_FINISH_H

#include "sd_memblk.h"
#include "sd_a_drv.h"

extern Uint8 sd_fin_cmd[10];    /* 8C12E350: the finish command: the word 0x8F, then 'S' 'E' 'G' 'A' at +6 */

Sint32 sdDrvFinish(void);

/* the library's routines this file calls (their addresses are in the names files) */
Sint32 sdMemBlkQueueGetPushNum(Sint32 *num);        /* 8C05F778 */
void sdSysServer(void);                             /* 8C0647AC */
Sint32 sdSysHostCmdOnce(void);                      /* 8C06461C */
Sint32 sdSndStopAll(void);                          /* 8C064460 */
Sint32 sdSndClearFxPrg(void);                       /* 8C063CF4 */
Sint32 FUN_8c05eb6c(void *cmd);                     /* 8C05EB6C: queues the host command */

#endif
