/* sd_a_drv.c: the sound driver's queries (Sega's sg_sd2): the exec counter the driver keeps (sdDrvGetExecCounter), the
   driver's own work words set up from its header (sdDrvGetInfo), and the check that the driver's ARM vector words are
   branch instructions (sdDrvCheckExecute). The driver's memory is the AICA's RAM; each word of it is read through the
   game's helpers (FUN_8c064170 and the others), as the game does. */
#include "sd_a_drv.h"
#include "sd_memblk.h"

/* 8C05DE1C: the driver's exec counter into *count (0xFFFFFFFF first, and when the driver is not running); the error
   0x7000203 for a null count, 0xD000001 when the library or the driver is not started; returns the error */
Sint32 sdDrvGetExecCounter(Uint32 *count)
{
    Sint32 err = 0;

    if (count == 0) {
        err = 0x7000203;
    } else {
        *count = 0xFFFFFFFFu;
        if (sd_state == 0 || DAT_8c12e42c != 1) {
            err = 0xD000001;
            *count = 0xFFFFFFFFu;
        } else {
            FUN_8c064170(*(Uint32 *)((Uint8 *)sd_state + SD_STATE_DRV_98) + 0x18, count);
        }
    }
    if (err != 0) sdSysErrTrap(sdDrvGetExecCounter, err);
    return err;
}

/* 8C05DE90: the driver's work pointers and sizes, read from the driver's work (the pointer at sd_state +0xA8): the
   state's pointer at +0x8C is the work's +0x20, and the words of the work's +0xC0 to +0xD4 are copied into the state
   at +0x90 to +0xA4 (the AICA RAM read by the helpers); the three bytes at +0x34 to +0x36 are set to 0x30, 8 and 8.
   Returns 0, or 0xD000001 when the library is not started */
Sint32 sdDrvGetInfo(void)
{
    Sint32 err = 0;
    Uint8 *st;
    Uint32 drv;

    if (sd_state == 0) {
        err = 0xD000001;
    } else {
        st = (Uint8 *)sd_state;
        drv = *(Uint32 *)(st + 0xA8);
        *(Uint32 *)(st + SD_STATE_DRV_8C) = drv + 0x20;
        FUN_8c0641c0(drv + 0x20, st + 0xAC);
        FUN_8c0641c0(drv + 0x21, st + 0xAD);
        FUN_8c0641c0(drv + 0x22, st + 0xAE);
        st[0xAF] = 0;
        FUN_8c06409c(drv + 0xC0, st + 0x90);
        FUN_8c06409c(drv + 0xC4, st + 0x94);
        FUN_8c06409c(drv + 0xC8, st + 0x98);
        FUN_8c06409c(drv + 0xCC, st + 0x9C);
        FUN_8c06409c(drv + 0xD0, st + 0xA0);
        FUN_8c06409c(drv + 0xD4, st + 0xA4);
        st[0x34] = 0x30;
        st[0x35] = 8;
        st[0x36] = 8;
    }
    if (err != 0) sdSysErrTrap(sdDrvGetInfo, err);
    return err;
}

/* 8C05DBFC: the first eight words of the driver in the AICA's RAM (offsets 0 to 0x1C) must each be a branch (the top
   byte 0xEA); returns 0, 0xD000001 when the library or the driver is not started, 0xB000001 for a word that is not */
Sint32 sdDrvCheckExecute(void)
{
    Sint32 err = 0;
    Uint32 off;
    Uint32 w;

    if (sd_state == 0 || DAT_8c12e42c != 1) {
        err = 0xD000001;
    } else {
        off = 0;
        do {
            FUN_8c064170(off, &w);
            if ((w & 0xFF000000u) != 0xEA000000u) {
                err = 0xB000001;
                break;
            }
            off += 4;
        } while ((Sint32)off < 0x20);
    }
    if (err != 0) sdSysErrTrap(sdDrvCheckExecute, err);
    return err;
}
