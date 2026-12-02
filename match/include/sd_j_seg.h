/* sd_j_seg.h: the first transfer of a bank segment (FUN_8c05d774) and the MLT download's transfer callback
   (mlt_download_ex_cb, 8C06138C), in match/src/sd_j_seg.c. The state's download fields are read by offset (sd_state,
   sd_state.h); the memory block routines are sd_memblk.h's, sd_c_memblk_cb.h's and sd_a_bank.h's. */
#ifndef SD_J_SEG_H
#define SD_J_SEG_H

#include "sd_memblk.h"
#include "sd_c_memblk_cb.h"
#include "sd_a_bank.h"
#include "sd_a_imask.h"

/* the routines this file calls that have no header of their own here */
Sint32 sdSndMemBlockGetMap(Sint32 bank_type, Sint32 bank_num, Sint32 *ptr, Sint32 *sz);   /* 8C063EE4 */
Sint32 sdMemBlkTransfer(SdMemBlk *p, Sint32 dst);                                          /* 8C05FE60 */
Sint32 sdMemBlkServer(void);                                                               /* 8C05FA68 */
Sint32 sdMltDownloadExFinish(void);                                                        /* 8C0614DA */

/* the interrupt mask as the routines leave it. SD_A_IMASK_MAX (sd_a_imask.h) saves it and sets it to 15, as the game
   does. Its SD_A_IMASK_SET does not restore it: the compiler folds the value it stores to the SR as it was, so the
   saved mask is lost. SD_J_IMASK_SET puts the saved mask back with the game's stc, and, or, ldc. The SR's inline asm
   works only on a register variable declared at the top of the routine (SD_J_SR_DECL, in the routine's own block):
   declared in a block of its own, the compiler loses the stc's result. SD_J_IMASK_RET does the same and gives the SR it
   leaves (the callbacks return it). The host build has no SR. */
#ifdef __MWERKS__
#define SD_J_SR_DECL       register Uint32 sr_j_
#define SD_J_IMASK_SET(im)  { asm { STC SR, sr_j_ } \
                              sr_j_ = (sr_j_ & 0xFFFFFF0F) | (((im) & 0x0F) << 4); asm { LDC sr_j_, SR } }
#define SD_J_IMASK_RET(im, ret)  { asm { STC SR, sr_j_ } \
                                   sr_j_ = (sr_j_ & 0xFFFFFF0F) | (((im) & 0x0F) << 4); asm { LDC sr_j_, SR } (ret) = sr_j_; }
#else
#define SD_J_SR_DECL       Uint32 sr_j_ = 0
#define SD_J_IMASK_SET(im)  ((void)(im), (void)sr_j_)
#define SD_J_IMASK_RET(im, ret)  ((ret) = 0, (void)(im))
#endif

/* the routines of sd_j_seg.c, in address order */
Sint32 FUN_8c05d774(SdMemBlk *handle, Sint32 type, Sint8 num);
Uint32 mlt_download_ex_cb(Sint32 *arg);

#endif
