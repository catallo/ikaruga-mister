/* sd_g_pstm_stop.c: a PCM stream closed and stopped (Sega's sg_sd2: sdPstmClose, sdPstmCloseAll and sdPstmOnMemStop):
   a stream's slots are given back to the library (their state bytes and the record's are set to 0xFF), its module is
   closed, and the on-memory flags and positions of a stream are cleared. Close and CloseAll mask the interrupts while
   they run (the SR's IMASK, put back at the end). */
#include "sd_g_pstm.h"
#include "sd_a_imask.h"

/* 8C061958: a stream closed: it is stopped (sdPstmStop), its parameters reset (sdPstmResetPrm, all slots), each of its
   open slots is given back (the state's slot table and the record's slot and bank bytes set to 0xFF), the state's open
   count drops by the record's, and its module is closed (sdModuleClose). NO_INIT without the state, HANDLE_NULL for a
   null handle; the first error (the stop's or the close's) goes to the trap */
Sint32 sdPstmClose(Sint8 *h)
{
    Uint32 im;
    Sint32 err = 0;
    Sint32 i;
    SdPstmPort *p;

    SD_A_IMASK_MAX(im);
    if (sd_state == 0) {
        err = 0xD000001;
    } else if (h == 0) {
        err = 0x7000103;
    } else {
        p = SD_G_PORT(h);
        err = sdPstmStop(h);
        if (err == 0) {
            sdPstmResetPrm(h, -1);
            for (i = 0; ; i++) {
                if (i >= p->open) break;
                SD_G_U8(0x3A + (Sint8)p->slot[i]) = 0xFF;
                p->slot[i] = 0xFF;
                p->bank[i] = 0xFF;
            }
            SD_G_U8(0x39) = (Uint8)((Sint8)SD_G_U8(0x39) - p->open);
            err = sdModuleClose(h);
        }
    }
    SD_A_IMASK_SET(im);
    if (err) sdSysErrTrap((void *)0x8C061958, err);
    return err;
}

/* 8C061A54: every stream that is open (its work block's word at +0x6C is 1, sixteen blocks of 0x70 from the state's
   work area at +0x2060) is closed (sdPstmClose), in order, until one fails. The interrupts are masked meanwhile */
Sint32 sdPstmCloseAll(void)
{
    Uint32 im;
    Sint32 err = 0;
    Sint32 off;
    Uint8 *hd;

    SD_A_IMASK_MAX(im);
    if (sd_state == 0) {
        err = 0xD000001;
    } else {
        for (off = 0; ; off += 0x70) {
            if (off >= 0x700) break;
            hd = SD_G_PTR(0) + 0x2060 + off;
            if (*(Sint32 *)(hd + 0x6C) == 1) {
                err = sdPstmClose((Sint8 *)hd);
                if (err) break;
            }
        }
    }
    SD_A_IMASK_SET(im);
    if (err) sdSysErrTrap((void *)0x8C061A54, err);
    return err;
}

/* 8C061F2C: a stream's on-memory flag (+0x264) is cleared, and its positions (one for each slot) too. NO_INIT without the
   state, HANDLE_NULL for a null handle; the error goes to the trap */
Sint32 sdPstmOnMemStop(Sint8 *h)
{
    Sint32 err = 0;
    Sint32 i;
    SdPstmPort *p;

    if (sd_state == 0) {
        err = 0xD000001;
    } else if (h == 0) {
        err = 0x7000103;
    } else {
        p = SD_G_PORT(h);
        p->onmem = 0;
        for (i = 0; i < p->num; i++) p->pos[i] = 0;
    }
    if (err) sdSysErrTrap((void *)0x8C061F2C, err);
    return err;
}
