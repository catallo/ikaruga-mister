/* sd_f_shot_set.c: the settings of a one-shot port that are staged as host commands or kept in its record: the FX input
   level (sdShotSetFxInLev) and the release mode (sdShotSetReleaseMode). */
#include "sd_f_shot.h"

/* the host command of the FX input level (8C12E94C): its word (0x1A), the port's number, the level plus 0x80 */
typedef struct {
    Uint32 id;
    Uint8 port;
    Uint8 lev;
} SD_F_CMD_FX_LEV;
extern SD_F_CMD_FX_LEV DAT_8c12e94c;

/* 8C0639E4: sets the FX input level of a one-shot port (-0x80 to 0x7F, the host command 0x1A carries it plus 0x80).
   NO_INIT without the library's state, HANDLE_NULL for a null handle. The error goes to the trap */
SDE_ERR sdShotSetFxInLev(SDSHOT handle, Sint8 fx_lev)
{
    SDE_ERR err = 0;

    if (sd_state == 0) {
        err = SDE_ERR_NO_INIT;
    } else if (handle == 0) {
        err = SDE_ERR_HANDLE_NULL;
    } else {
        DAT_8c12e94c.id = 0x1A;
        DAT_8c12e94c.port = SD_F_SHOT_PORT(handle);
        DAT_8c12e94c.lev = (Uint8)(fx_lev + 0x80);
        err = FUN_8c05eb6c(&DAT_8c12e94c);
    }
    if (err) sdSysErrTrap((void *)0x8C0639E4, err);
    return err;
}

/* 8C063B0C: sets the release mode of a one-shot port (kept in its record, +0x68): ENABLE or DISABLE, else
   PRM_ILLEGAL_VALUE. NO_INIT without the library's state, HANDLE_NULL for a null handle */
SDE_ERR sdShotSetReleaseMode(SDSHOT handle, SDE_PORT_RELEASE_MODE release_mode)
{
    SDE_ERR err = 0;

    if (sd_state == 0) {
        err = SDE_ERR_NO_INIT;
    } else if (handle == 0) {
        err = SDE_ERR_HANDLE_NULL;
    } else if (release_mode == SDE_PORT_RELEASE_MODE_ENABLE || release_mode == SDE_PORT_RELEASE_MODE_DISABLE) {
        SD_F_SHOT_RELEASE(handle) = release_mode;
    } else {
        err = SDE_ERR_PRM_ILLEGAL_VALUE;
    }
    if (err) sdSysErrTrap((void *)0x8C063B0C, err);
    return err;
}
