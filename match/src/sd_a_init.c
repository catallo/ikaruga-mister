/* sd_a_init.c: the start of the sound driver (Sega's sdDrvInit, sg_sd2). It takes the driver image from a memory
   block's user set (a 'VRDS' header of 0x20 bytes, then the image), checks the header, resets the ARM7, has the image
   sent to the AICA, and waits for the driver to answer ('DPMD' cleared, the exec counter at 10 or more, 'EXEC' in its
   work). The callback of the block is then set as the real use's, and the start is finished (FUN_8c05f2fc). Errors go
   through sdSysErrTrap. */
#include "sd_a_init.h"

/* 8C05DF8C: starts the driver from the user set of the block handle; returns 0, or the error (0x7000103 for a null
   handle, 0x9000101 for no driver magic, 0xB000002 for a bad header, the image size out of range) */
Sint32 sdDrvInit(SdMemBlk *handle)
{
    Uint8 *img = 0;             /* the user set's buffer: the driver image */
    Uint32 cnt;                 /* the exec counter (sdDrvGetExecCounter) */
    Uint32 sta;                 /* the driver's work word the loop waits for */
    void *cb, *cb_arg;
    Sint32 err = 0;
    Sint32 sz;

    if (handle == 0) {
        err = 0x7000103;
    } else {
        sdMemBlkGetUserSetPtr(handle, (void **)&img);
        if (*(Uint32 *)img != SD_DRV_MAGIC) {
            err = 0x9000101;
        } else if (img[16] != 2) {
            err = 0xB000002;
        } else if (*(Uint32 *)img != SD_DRV_MAGIC) {
            err = 0x9000101;    /* the game checks the magic word again: the same read, so this is never taken */
        } else if (img[4] != 2) {
            err = 0xB000002;
        } else {
            /* the image size: bytes 64 to 66 as the top three bytes of a word (its low byte is 0) */
            sz = (Sint32)(((Uint32)img[64] << 24) | ((Uint32)img[65] << 16) | ((Uint32)img[66] << 8));
            if (sz > 0x24FFFFF && sz < 0x3000000) {
                sdArm7ResetKeep();
                sdSndMemClear(0, 0x800000);
                sdMemBlkSetRealUseAll(handle, img + 0x20, *(Uint32 *)(img + 8) - 0x20, (void *)SD_MEMBLK_SYNC, 0);
                sdMemBlkTransfer(handle, 0);
                sdDrvGetInfo();
                sdArm7ResetRel();
                DAT_8c12e42c = 1;
                do {
                    sdDrvGetExecCounter(&cnt);
                } while (cnt == SD_DRV_COUNT_BUSY);
                do {
                    sdDrvGetExecCounter(&cnt);
                } while (cnt < 10);
                do {
                    FUN_8c064170((Uint32)*(Uint8 **)((Uint8 *)sd_state + SD_STATE_DRV_8C) + 0xD8, &sta);
                } while (sta != SD_DRV_EXEC_DONE);
                sdMemBlkGetUserSetCallback(handle, &cb, &cb_arg);
                sdMemBlkSetRealUseCallback(handle, cb, cb_arg);
                FUN_8c05f2fc(handle);
                return 0;
            }
            err = 0xB000002;
        }
    }
    if (err != 0) sdSysErrTrap(sdDrvInit, err);
    return err;
}
