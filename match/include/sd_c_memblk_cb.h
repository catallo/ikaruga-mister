/* sd_c_memblk_cb.h: the memory block handles' fields (match/src/sd_c_memblk_cb.c): the getters of the real use's size
   and the user set's callback, buffer and size, and the routines that run a handle's callbacks. */
#ifndef SD_C_MEMBLK_CB_H
#define SD_C_MEMBLK_CB_H

#include "sd_c_state.h"

Sint32 sdMemBlkGetRealUseSz(SdMemBlk *p, Uint32 *sz);
Sint32 sdMemBlkGetUserSetCallback(SdMemBlk *p, void **cb, void **arg);
Sint32 sdMemBlkGetUserSetPtr(SdMemBlk *p, void **ptr);
Sint32 sdMemBlkGetUserSetSz(SdMemBlk *p, Uint32 *sz);
Sint32 sdMemBlkExecuteRealUseCallback(SdMemBlk *p);
Sint32 sdMemBlkExecuteUserSetCallback(SdMemBlk *p);
Sint32 sd_memblk_exec_real_trap(SdMemBlk *p);     /* 8C05F2FC: the real use's callback, its error trapped */

#endif
