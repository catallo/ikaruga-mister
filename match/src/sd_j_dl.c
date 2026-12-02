/* sd_j_dl.c: the bank download routines of the sound library (Sega's sg_sd2): FUN_8c05d478, the start of a bank's
   download (a bank that fits the state's limit goes through sdBankDownloadSimple; otherwise the bank's header is checked
   against the segment and its transfer started, with sdBankDownloadCallback as the callback), sdBankDownloadSimple (the
   whole bank, by its sound memory block), and sdBankDownloadCallback (the transfer callback: the bytes the block took are
   taken off the rest, and the next piece is started, or the download is finished). The callback returns the SR it
   leaves. The interrupt mask is set while the routines run. */
#include "sd_j_dl.h"

/* the bank download's transfer callback, sdBankDownloadCallback (8C05D6BC): by its address on the SH-4, as the game
   passes it (the test compares the value); by name natively, where that address holds no code that runs */
#ifdef __MWERKS__
#define SD_J_DL_CB ((void *)0x8C05D6BC)
#else
Uint32 sdBankDownloadCallback(Sint32 *arg);
#define SD_J_DL_CB ((void *)sdBankDownloadCallback)
#endif

/* the state's download fields, by offset (sd_state, 8C12E430) */
#define SD_J_W(off)  (*(Sint32 *)((Uint8 *)sd_state + (off)))

/* 8C05D478: starts a bank's download into a memory block: returns 0, or the error (0xD000001 without the library,
   0x7000103 for a null handle, 0x6000001 when the state's handle is busy or none, 0x9000001 for a bank of another
   type, 0x9000002 for a bad bank, 0x9000004 for another number). The error goes to the trap. A bank that fits the
   state's limit (+0x460) is downloaded by sdBankDownloadSimple, whose result is not returned. */
Sint32 FUN_8c05d478(SdMemBlk *handle, Sint32 type, Sint32 num)
{
    Uint32 im;
    SD_J_SR_DECL;
    Sint32 err = 0;
    Sint32 cap;                 /* the state's limit (+0x460): the transfer's size */
    Sint32 *p = 0;              /* local_2c: the user set's buffer, as words */
    Sint32 map_ptr = 0;         /* local_28: the sound memory block's address */
    Sint32 map_sz = 0;          /* local_24: its size */

    SD_A_IMASK_MAX(im);
    if (sd_state == 0) {
        err = 0xD000001;
    } else if (handle == 0) {
        err = 0x7000103;
    } else {
        cap = SD_J_W(0x460);
        sdMemBlkGetUserSetPtr(handle, (void **)&p);
        if (cap == 0x800000 || !(cap > 0) || !(p[2] > cap)) {
            sdBankDownloadSimple(handle, type, (Sint8)num);
        } else if (SD_J_W(0x45C) == 0 || SD_J_W(0x45C) == -1) {
            err = 0x6000001;
        } else {
            err = sdSndMemBlockGetMap(type, num, &map_ptr, &map_sz);
            SD_J_W(0x43C) = (Sint32)p;
            SD_J_W(0x440) = type;
            SD_J_W(0x444) = p[2];
            SD_J_W(0x448) = (Sint8)num;
            SD_J_W(0x44C) = map_ptr;
            SD_J_W(0x450) = p[2];
            SD_J_W(0x454) = 0;
            SD_J_W(0x45C) = (Sint32)handle;
            if (p[0] != type) {
                err = 0x9000001;
            } else if (!(((Uint8 *)p)[4] == 2 && p[2] <= map_sz)) {
                err = 0x9000002;
            } else {
                sdMemBlkSetPrm((SdMemBlk *)SD_J_W(0x438), p, cap, SD_J_DL_CB, (void *)((Uint8 *)sd_state + 0x438));
                sdMemBlkSetStat((SdMemBlk *)SD_J_W(0x45C), 2);
                sdMemBlkTransfer((SdMemBlk *)SD_J_W(0x438), map_ptr);
            }
        }
    }
    SD_J_IMASK_SET(im);
    if (err != 0) sdSysErrTrap(FUN_8c05d478, err);
    return err;
}

/* 8C05D5D6: downloads a whole bank (of a type and number) from a memory block's user set into its sound memory
   block: the bank's type must be the user set's first word, its byte 4 must be 2, and it must fit the block. Returns 0
   or the error (0x9000110 with no sound memory block, 0x9000001 for another type, 0x9000002 for a bad bank). The error
   goes to the trap. */
Sint32 sdBankDownloadSimple(SdMemBlk *handle, Sint32 type, Sint8 num)
{
    Uint32 im;
    SD_J_SR_DECL;
    Sint32 err;
    Sint32 ptr;                /* local_20: the sound memory block's address (the call sets it) */
    Sint32 sz;                  /* local_1c: its size (the block's call sets it) */
    Sint32 *p = 0;              /* local_24: the user set's buffer, as words */

    SD_A_IMASK_MAX(im);
    /* each error leaves by done, as the game's branches do: the SR's T bit is the last compare's (the test of the result
       of the transfer, the test of the block's address, ...) */
    err = sdSndMemBlockGetMap(type, num, &ptr, &sz);
    if (err != 0) goto done;
    if (ptr == 0) {
        err = 0x9000110;
        goto done;
    }
    if (!(sz > 0)) {
        err = 0x9000110;
        goto done;
    }
    sdMemBlkGetUserSetPtr(handle, (void **)&p);
    if (*p != type) {
        err = 0x9000001;
        goto done;
    }
    if (((Uint8 *)p)[4] != 2) {
        err = 0x9000002;
        goto done;
    }
    if (!(p[2] <= sz)) {
        err = 0x9000002;
        goto done;
    }
    err = sdMemBlkTransfer(handle, ptr);
    if (err != 0) {
        SD_J_IMASK_SET(im);
        sdSysErrTrap(sdBankDownloadSimple, err);
        return err;
    }
    SD_J_IMASK_SET(im);
    return 0;
done:
    SD_J_IMASK_SET(im);
    if (err != 0) sdSysErrTrap(sdBankDownloadSimple, err);
    return err;
}

/* 8C05D6BC: the transfer callback of a bank's download (its argument: the state's download record at +0x438, the
   memory block, the bytes still to do at +0x450, the user set's position at +0x43C, the sound memory block's at +0x44C,
   the handle's callback argument at +0x45C). The bytes the block took are taken off, and the next piece is started
   (sdMemBlkSetPrm and sdMemBlkTransfer) or, with none left, the handle's state is set to 1 and its real use's callback
   run. Returns the SR it leaves. */
Uint32 sdBankDownloadCallback(Sint32 *arg)
{
    Uint32 im;
    SD_J_SR_DECL;
    Uint32 sr;
    Sint32 sz;                  /* the real use's size: the bytes the block took (the getter sets it) */
    Sint32 left;                /* the bytes still to do */
    Sint32 n;                   /* the next piece's size */
    SdMemBlk *h;

    SD_A_IMASK_MAX(im);
    sdMemBlkGetRealUseSz((SdMemBlk *)arg[0], (Uint32 *)&sz);
    left = arg[6] - sz;
    arg[6] = left;
    if (left <= 0) {
        sdMemBlkSetStat((SdMemBlk *)arg[9], 1);
        sd_memblk_exec_real_trap((SdMemBlk *)arg[9]);
        arg[9] = 0;
    } else {
        h = (SdMemBlk *)arg[0];
        arg[1] += sz;
        arg[5] += sz;
        n = sz >= arg[6] ? arg[6] : sz;
        sdMemBlkSetPrm(h, (void *)arg[1], n, SD_J_DL_CB, arg);
        sdMemBlkTransfer(h, arg[5]);
    }
    SD_J_IMASK_RET(im, sr);
    return sr;
}
