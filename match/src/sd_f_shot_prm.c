/* sd_f_shot_prm.c: resetting a one-shot port's parameters (Sega's sg_sd2: sdShotResetPrm): the host command 0x1E through
   the queue, then the port's record is set to the default parameters (sdShotSetDefaultPrm). */
#include "sd_f_shot.h"

/* the host command of a reset of a port (8C12E938): its word (0x1E) and the port's number */
typedef struct {
    Uint32 id;
    Uint8 port;
} SD_F_CMD_RESET;
extern SD_F_CMD_RESET DAT_8c12e938;

/* the default parameters of a port (8C0DA808): three blocks of 32 bytes, copied to the port's record at +4, +0x24 and
   +0x44 (the game's _quick_evn_mvn, a copy of the size in r0 from r2 to r1; memcpy here, the same bytes) */
extern Uint8 DAT_8c0da808[];
extern void *memcpy();

/* 8C063760: resets the parameters of a one-shot port: the host command 0x1E (the port), and when it is queued, the
   port's default parameters (sdShotSetDefaultPrm). HANDLE_NULL for a null handle. The error goes to the trap */
SDE_ERR sdShotResetPrm(SDSHOT handle)
{
    SDE_ERR err = 0;

    if (handle == 0) {
        err = SDE_ERR_HANDLE_NULL;
    } else {
        DAT_8c12e938.id = 0x1E;
        DAT_8c12e938.port = SD_F_SHOT_PORT(handle);
        err = FUN_8c05eb6c(&DAT_8c12e938);
        if (err == 0) sdShotSetDefaultPrm(handle);
    }
    if (err) sdSysErrTrap((void *)0x8C063760, err);
    return err;
}

/* 8C0637C4: sets a one-shot port's parameters to their defaults (the three blocks of DAT_8c0da808). NO_INIT without the
   library's state, HANDLE_NULL for a null handle. The error goes to the trap */
SDE_ERR sdShotSetDefaultPrm(SDSHOT handle)
{
    SDE_ERR err = 0;

    if (sd_state == 0) {
        err = SDE_ERR_NO_INIT;
    } else if (handle == 0) {
        err = SDE_ERR_HANDLE_NULL;
    } else {
        memcpy((Uint8 *)handle + 4, DAT_8c0da808, 32);
        memcpy((Uint8 *)handle + 0x24, DAT_8c0da808, 32);
        memcpy((Uint8 *)handle + 0x44, DAT_8c0da808, 32);
    }
    if (err) sdSysErrTrap((void *)0x8C0637C4, err);
    return err;
}
