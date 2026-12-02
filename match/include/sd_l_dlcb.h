/* sd_l_dlcb.h: the bank download's transfer callback (sdBankDownloadExCallback, 8C05D9A8, in match/src/sd_l_dlcb.c)
   and the download record it works on: the state's download fields at sd_state+0x438 (sd_state.h), which FUN_8c05d774
   (sd_j_seg.c) sets and passes to the callback as its argument. */
#ifndef SD_L_DLCB_H
#define SD_L_DLCB_H

#include "sd_j_seg.h"

/* the download record (sd_state+0x438) */
typedef struct SdBankDl {
    SdMemBlk *handle;       /* +0x00 (+0x438): the memory block the piece is transferred from */
    Uint8 *data;            /* +0x04 (+0x43C): where the next bytes start: moved on by what the block took */
    Sint32 typ;             /* +0x08 (+0x440): the bank's type */
    Sint32 bank_sz;         /* +0x0C (+0x444): the bank's size (the header's word at +8) */
    Sint32 num;             /* +0x10 (+0x448): the bank's number */
    Sint32 dst;             /* +0x14 (+0x44C): the transfer's destination: moved on too */
    Sint32 left;            /* +0x18 (+0x450): the bytes still to do */
    Sint32 unk_1c[2];       /* +0x1C, +0x20 (+0x454, +0x458): not read by the callback */
    SdMemBlk *done;         /* +0x24 (+0x45C): the handle set to status 1 when nothing is left */
    Sint32 max;             /* +0x28 (+0x460): the state's transfer limit: the largest piece */
} SdBankDl;

/* the routine of sd_l_dlcb.c */
Uint32 sdBankDownloadExCallback(Sint32 *param_1);   /* 8C05D9A8 */

#endif
