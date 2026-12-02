/* sd_c_memblk_queue.h: the memory block queue (match/src/sd_c_memblk_queue.c): sdMemBlkQueueInit, GetPushNum, Pop and
   Push, the queue's state at +0x78 to +0x88 of the library's state (sd_c_state.h). */
#ifndef SD_C_MEMBLK_QUEUE_H
#define SD_C_MEMBLK_QUEUE_H

#include "sd_c_state.h"

Sint32 sdMemBlkQueueInit(void *buf, Sint32 n);
Sint32 sdMemBlkQueueGetPushNum(Sint32 *n);
Sint32 sdMemBlkQueuePop(void **blk, void **arg);
Sint32 sdMemBlkQueuePush(SdMemBlk *p, Uint32 arg);

#endif
