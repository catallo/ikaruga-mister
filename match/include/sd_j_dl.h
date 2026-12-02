/* sd_j_dl.h: the bank download routines of match/src/sd_j_dl.c: FUN_8c05d478 (a bank's download start, the simple
   and the checked forms), sdBankDownloadSimple and sdBankDownloadCallback (its transfer callback). The state's
   download fields are read by offset (sd_state.h); the memory block routines are as sd_j_seg.h gives them. */
#ifndef SD_J_DL_H
#define SD_J_DL_H

#include "sd_j_seg.h"

/* the routines of sd_j_dl.c, in address order */
Sint32 FUN_8c05d478(SdMemBlk *handle, Sint32 type, Sint32 num);
Sint32 sdBankDownloadSimple(SdMemBlk *handle, Sint32 type, Sint8 num);
Uint32 sdBankDownloadCallback(Sint32 *arg);

#endif
