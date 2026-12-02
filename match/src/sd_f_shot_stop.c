/* sd_f_shot_stop.c: stopping one-shot sounds (Sega's sg_sd2: sdShotStop, sdShotStopAll): the host commands 0x12 and 0x1F
   through the queue. */
#include "sd_f_shot.h"

/* the host command of a stop of one port (8C12E960): its word (0x12), the port's number, and whether the port's release
   is not enabled (1 when its release mode is not ENABLE) */
typedef struct {
    Uint32 id;
    Uint8 port;
    Uint8 no_release;
} SD_F_CMD_STOP;
extern SD_F_CMD_STOP DAT_8c12e960;

/* the host command of a stop of every port (8C12E974): its word, 0x1F */
extern Uint32 DAT_8c12e974;

/* 8C063C24: stops the sound of a one-shot port. NO_INIT without the library's state, HANDLE_NULL for a null handle. The
   error goes to the trap */
SDE_ERR sdShotStop(SDSHOT handle)
{
    SDE_ERR err = 0;

    if (sd_state == 0) {
        err = SDE_ERR_NO_INIT;
    } else if (handle == 0) {
        err = SDE_ERR_HANDLE_NULL;
    } else {
        DAT_8c12e960.id = 0x12;
        DAT_8c12e960.port = SD_F_SHOT_PORT(handle);
        DAT_8c12e960.no_release = (SD_F_SHOT_RELEASE(handle) != SDE_PORT_RELEASE_MODE_ENABLE);
        err = FUN_8c05eb6c(&DAT_8c12e960);
    }
    if (err) sdSysErrTrap((void *)0x8C063C24, err);
    return err;
}

/* 8C063CA8: stops the sound of every one-shot port (the host command 0x1F). NO_INIT without the library's state. The
   error goes to the trap */
SDE_ERR sdShotStopAll(void)
{
    SDE_ERR err = 0;

    if (sd_state == 0) {
        err = SDE_ERR_NO_INIT;
    } else {
        DAT_8c12e974 = 0x1F;
        err = FUN_8c05eb6c(&DAT_8c12e974);
    }
    if (err) sdSysErrTrap((void *)0x8C063CA8, err);
    return err;
}
