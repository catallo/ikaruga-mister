/* sd_h_shot_close.c: closing a one-shot port (Sega's sg_sd2: sdShotClose, sdShotCloseAll). A port is closed by stopping
   its sound (sdShotStop), resetting its parameters (sdShotResetPrm) and closing its module (sdModuleClose); the library's
   count of ports open goes down by one when that closed. Interrupts are masked while the port is closed. The closing of
   every port in use goes through sdShotClose, and stops at the first refusal. */
#include "sd_f_shot.h"
#include "sd_a_imask.h"

SDE_ERR sdModuleClose(void *handle);    /* 8C06158C: a module's handle closed (sd_e_module.c; declared here, as sd_e_module.h's sdModuleOpen clashes with sd_f_shot.h) */

/* 8C062E84: a one-shot port closed. NO_INIT without the library's state, HANDLE_NULL for a null handle. The error goes to
   the trap, after the interrupts are restored */
SDE_ERR sdShotClose(SDSHOT handle)
{
    SDE_ERR err = 0;
    Uint32 im;

    SD_A_IMASK_MAX(im);
    if (sd_state == 0) {
        err = SDE_ERR_NO_INIT;
    } else if (handle == 0) {
        err = SDE_ERR_HANDLE_NULL;
    } else {
        sdShotStop(handle);
        sdShotResetPrm(handle);
        err = sdModuleClose(handle);
        if (err == 0) SD_F_STATE_U8(0x38) -= 1;
    }
    SD_A_IMASK_SET(im);
    if (err) sdSysErrTrap((void *)0x8C062E84, err);
    return err;
}

/* 8C062F28: every one-shot port in use closed (a port is in use when its flag at +0x4CC of the library's port table is 1;
   the ports are 0x70 bytes apart, from the table's +0x460, sixty-four of them). The first close refused ends it. NO_INIT
   without the library's state. The interrupts are masked meanwhile, and the error goes to the trap after they are restored */
SDE_ERR sdShotCloseAll(void)
{
    SDE_ERR err = 0;
    Uint32 im, off;

    SD_A_IMASK_MAX(im);
    if (sd_state == 0) {
        err = SDE_ERR_NO_INIT;
    } else {
        off = 0;
        for (;;) {
            if (*(Sint32 *)(*(Uint8 **)sd_state + off + 0x4CC) == 1) {
                err = sdShotClose((SDSHOT)(*(Uint8 **)sd_state + 0x460 + off));
                if (err != 0) break;
            }
            off += 0x70;
            if (off >= 0x1C00) break;
        }
    }
    SD_A_IMASK_SET(im);
    if (err) sdSysErrTrap((void *)0x8C062F28, err);
    return err;
}
