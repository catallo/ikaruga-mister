/* sd_b_start.h: the sound library's start-up routine that the game calls before it loads the sound driver (8C05EC34):
   starts the library, and registers the vertical blank server (sdSysVsyncServer) on the interrupt chain. */
#ifndef SD_B_START_H
#define SD_B_START_H

#include "sd_memblk.h"

Sint32 sdSysInit(Sint32 a, Sint32 b, Sint32 c);       /* 8C06498C: the library's start */
void sdSysVsyncServer();                          /* 8C064918 */
Sint32 syChainAddHandler(Sint32 a, void *handler, Sint32 b, Sint32 c);   /* 8C02C14C */
extern char *DAT_8c0d7a60;      /* 8C0D7A60: the pointer to the version string ("sd2 for DC Ver 2.50.17 Build Feb ...") */
Sint32 FUN_8c05ec34(void);                                    /* 8C05EC34 */

#endif
