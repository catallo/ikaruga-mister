/* sd_l_dlcb.c: the bank download's transfer callback (sdBankDownloadExCallback, 8C05D9A8). When a piece of a bank
   segment has been transferred, the bytes the block took are taken off the download record (SdBankDl, sd_state+0x438):
   the next piece is started, its size the least of the bytes left, the finishing block's user set size and the
   state's limit; or, with nothing left, the finishing block's status is set to 1 and its user set callback is run.
   The callback's return is the SR it leaves (SD_J_IMASK_RET). The interrupt mask is set while it runs. */
#include "sd_l_dlcb.h"

/* the callback's own address, as the game passes it to sdMemBlkSetPrm (the test compares the value on the SH-4); by
   name natively, where that address holds no code that runs */
#ifdef __MWERKS__
#define SD_L_SELF  ((void *)0x8C05D9A8)
#else
#define SD_L_SELF  ((void *)sdBankDownloadExCallback)
#endif

/* 8C05D9A8: the transfer callback. Its argument is the download record. */
Uint32 sdBankDownloadExCallback(Sint32 *param_1)
{
    Uint32 im;
    SD_J_SR_DECL;
    Uint32 sr;
    SdBankDl *dl = (SdBankDl *)param_1;
    void *ptr;                  /* the transferred block's user set buffer (not used here, the game reads it) */
    Sint32 sz;                  /* the transferred block's user set size: the bytes the block took */
    Sint32 done_sz;             /* the finishing block's user set size */
    Sint32 next;                /* the next piece's size: the finishing block's size, or the limit when that is less */
    Sint32 n;                   /* the next piece: the bytes left when those are less */

    SD_A_IMASK_MAX(im);
    sdMemBlkGetUserSetPtr(dl->handle, &ptr);
    sdMemBlkGetUserSetSz(dl->handle, (Uint32 *)&sz);
    sdMemBlkGetUserSetSz(dl->done, (Uint32 *)&done_sz);
    dl->left -= sz;
    dl->data += sz;
    dl->dst += sz;
    if (dl->left > 0) {
        /* the next piece of the segment, with this callback again when it is done */
        next = dl->max;
        if (done_sz <= next) next = done_sz;
        n = (next >= dl->left) ? dl->left : next;
        sdMemBlkSetPrm(dl->handle, dl->data, n, SD_L_SELF, dl);
        sdMemBlkTransfer(dl->handle, dl->dst);
    } else {
        /* nothing left: the finishing block is ready, and its callback runs */
        sdMemBlkSetStat(dl->done, 1);
        sdMemBlkExecuteUserSetCallback(dl->done);
    }
    SD_J_IMASK_RET(im, sr);
    return sr;
}
