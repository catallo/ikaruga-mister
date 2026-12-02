/* sd_state.h: the sound library's state (sd_state, 8C12E430): the struct of its first part (SdState, whose fields the
   memory-block routines read) and the pointer, defined once in sd_memblk.c. It is a header of its own, with no SDK
   declaration in it, so that sd_memblk.h (the memory blocks) and sd2_sys.h (sg_sd.h's declarations: the memory block
   routines there take SDMEMBLK, not SdMemBlk) can both include it. The fields past the first part are read by offset,
   as (Uint8 *)sd_state + offset. */
#ifndef SD_STATE_H
#define SD_STATE_H

#include "sdk.h"

struct SdMemBlk;

typedef struct SdState {
    Uint8 unk_00[0x4C];
    struct SdMemBlk *memblk;    /* +0x4C: the 64 handles */
    Uint8 unk_50[4];
    Sint32 memblk_use;          /* +0x54: the handles in use (sdMemBlkCreate adds one) */
} SdState;

extern SdState *sd_state;       /* 8C12E430: the library's state (its work area), 0 until the library is started */

#endif
