/* sd_g_pstm_reset.c: resetting a PCM stream's parameters to the defaults (Sega's sg_sd2: sdPstmResetPrm and
   sdPstmResetPrmWrk): for each slot asked for, the host command 0x2E (with the slot's number) goes through the queue,
   then that slot's default parameters are set in the record (sdPstmResetPrmWrk). */
#include "sd_g_pstm.h"

extern void *memcpy();     /* the game's memcpy (the game's quick move of 32 bytes, the same bytes) */

/* 8C0622E4: the default parameters of a slot (-1: each slot) are copied into the record: the 32 bytes of
   sd_pstm_prm_def go to the slot's blocks at +0x8C, +0x10C and +0x18C. NO_INIT without the state, HANDLE_NULL for a
   null handle; the error goes to the trap */
Sint32 sdPstmResetPrmWrk(Sint8 *h, Sint32 slot)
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
        for (i = 0; i < 4; i++) {
            if (slot == i || slot == -1) {
                memcpy(&p->prm_b[i], sd_pstm_prm_def, 32);
                memcpy(&p->prm_c[i], sd_pstm_prm_def, 32);
                memcpy(&p->prm_d[i], sd_pstm_prm_def, 32);
            }
        }
    }
    if (err) sdSysErrTrap((void *)0x8C0622E4, err);
    return err;
}

/* 8C062210: the parameters of a slot (-1: every slot) reset: for each slot the stream has (its driver slot number not
   -1), the host command 0x2E with that number is queued and, when it is, the slot's defaults are set
   (sdPstmResetPrmWrk). The first error stops the slots and goes to the trap */
Sint32 sdPstmResetPrm(Sint8 *h, Sint8 slot)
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
        for (i = 0; i < 4; i++) {
            if ((slot == i || slot == -1) && (Sint8)p->slot[i] >= 0) {
                sd_pstm_cmd_reset.id = 0x2E;
                sd_pstm_cmd_reset.arg[0] = p->slot[i];
                err = FUN_8c05eb6c(&sd_pstm_cmd_reset);
                if (err) break;
                sdPstmResetPrmWrk(h, i);
            }
        }
    }
    if (err) sdSysErrTrap((void *)0x8C062210, err);
    return err;
}
