/* sd_a_finish.c: the sound driver's finish (Sega's sdDrvFinish, sg_sd2): it waits until the memory blocks' queue is
   empty and the driver's check passes, stops every sound and the FX program, queues the host command 'SEGA' and waits
   for the driver to answer it (the AICA's work words, read through the game's helpers), then clears the driver flag.
   The interrupt mask is raised meanwhile, and put back at the end. Errors go through sdSysErrTrap. */
#include "sd_a_finish.h"
#include "sd_a_imask.h"

Uint8 sd_fin_cmd[10];   /* 8C12E350: the finish command */

/* 8C05DC84: finishes the driver; returns 0, or the error (0xD000001 when the library is not started, or the error of
   the check, of the queueing of the command) */
Sint32 sdDrvFinish(void)
{
    Sint32 err = 0;
    Uint32 old;             /* the interrupt mask on entry */
    Sint32 n;               /* the queue's count */
    Sint32 host;            /* the host command server's result */
    Sint8 byte;             /* the byte the driver's work reports (FUN_8c0641c0) */
    Sint32 word;            /* the word the driver's work reports (FUN_8c064170) */

    SD_A_IMASK_MAX(old);
    if (sd_state == 0) {
        err = 0xD000001;
    } else {
        do {
            sdMemBlkQueueGetPushNum(&n);
            sdSysServer();
        } while (n > 0);
        err = sdDrvCheckExecute();
        if (err == 0) {
            sdSndStopAll();
            sdSndClearFxPrg();
            do {
                host = sdSysHostCmdOnce();
                sdSysServer();
            } while (host != 0);
            do {
                FUN_8c0641c0(*(Uint32 *)((Uint8 *)sd_state + SD_STATE_DRV_98), &byte);
                sdSysServer();
            } while (byte != 0);
            while (*(Uint32 *)((Uint8 *)sd_state + 0x6C) != 0) {
                sdSysServer();
            }
            *(Uint32 *)sd_fin_cmd = 0x8F;
            sd_fin_cmd[6] = 0x53;   /* 'S' */
            sd_fin_cmd[7] = 0x45;   /* 'E' */
            sd_fin_cmd[8] = 0x47;   /* 'G' */
            sd_fin_cmd[9] = 0x41;   /* 'A' */
            err = FUN_8c05eb6c(sd_fin_cmd);
            if (err == 0) {
                do {
                    host = sdSysHostCmdOnce();
                    sdSysServer();
                } while (host != 0);
                while (*(Uint32 *)((Uint8 *)sd_state + 0x6C) != 0) {
                    sdSysServer();
                }
                do {
                    FUN_8c0641c0(*(Uint32 *)((Uint8 *)sd_state + SD_STATE_DRV_98), &byte);
                    sdSysServer();
                } while (byte != 0);
                do {
                    FUN_8c064170((Uint32)*(Uint8 **)((Uint8 *)sd_state + SD_STATE_DRV_8C) + 0xD8, &word);
                    sdSysServer();
                } while (word != -1);
                DAT_8c12e42c = 0;
                err = 0;
            }
        }
    }
    SD_A_IMASK_SET(old);
    if (err != 0) sdSysErrTrap(sdDrvFinish, err);
    return err;
}
