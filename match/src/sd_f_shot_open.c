/* sd_f_shot_open.c: opening a one-shot port (Sega's sg_sd2: sdShotOpen). */
#include "sd_f_shot.h"

/* 8C0635C8: opens a one-shot port: the module opens the port for the handle, and the number of ports open (state
   +0x38) goes up by one. NO_INIT without the library's state, HANDLE_NULL for a null handle, MODULE_SLOT_NO_ENOUGH when
   every slot (state +0x35) is open. The error goes to the trap, after the interrupt mask is put back */
SDE_ERR sdShotOpen(SDSHOT *handle)
{
    Uint32 im;
    SDE_ERR err = 0;

    SD2_IMASK_MAX(im);
    if (sd_state == 0) {
        err = SDE_ERR_NO_INIT;
    } else if (handle == 0) {
        err = SDE_ERR_HANDLE_NULL;
    } else if (SD_F_STATE_U8(0x38) == SD_F_STATE_U8(0x35)) {
        err = SDE_ERR_MODULE_SLOT_NO_ENOUGH;
    } else {
        err = sdModuleOpen(handle, SD_F_MODULE_SHOT);
        if (err == 0) SD_F_STATE_U8(0x38) += 1;
    }
    SD2_IMASK_SET(im);
    if (err) sdSysErrTrap((void *)0x8C0635C8, err);
    return err;
}
