/* sd_f_shot_fade.c: a one-shot port's pan and volume, set at once or faded over a time (Sega's sg_sd2: sdShotSetPan,
   sdShotSetVol). The port's record keeps the level (<< 8) it is set to (+8 pan, +4 volume), the level it is now (+0x28,
   +0x24) and the step of the fade (+0x48, +0x44). The level sent to the driver is the level now, rounded to a byte. */
#include "sd_f_shot.h"

/* a field of the port's handle, as a signed word */
#define SD_F_SHOT_I32(h, off)  (*(Sint32 *)((Uint8 *)(h) + (off)))

/* the driver's routines of the one-shot port's pan and volume (sd_b_drv.c): the handle's record and the level, a byte */
extern Sint32 sdDrvShotSetPan(Uint8 *p, Sint8 pan);
extern Sint32 sdDrvShotSetVol(Uint8 *p, Sint8 vol);

/* 8C063A58: sets a one-shot port's pan (-128 left to 127 right, 0 centre) at once (fade_time 0) or faded over fade_time.
   NO_INIT without the library's state, HANDLE_NULL for a null handle, PRM_OVER_RANGE for a negative fade time. The
   driver is told the level now. The error goes to the trap */
SDE_ERR sdShotSetPan(SDSHOT handle, Sint8 pan, Sint32 fade_time)
{
    SDE_ERR err = 0;
    Sint32 lev;

    if (sd_state == 0) {
        err = SDE_ERR_NO_INIT;
    } else if (handle == 0) {
        err = SDE_ERR_HANDLE_NULL;
    } else {
        SD_F_SHOT_I32(handle, 8) = (Sint32)pan << 8;
        if (fade_time == 0) {
            SD_F_SHOT_I32(handle, 0x28) = SD_F_SHOT_I32(handle, 8);
            SD_F_SHOT_I32(handle, 0x48) = 0;
        } else if (fade_time < 0) {
            err = SDE_ERR_PRM_OVER_RANGE;
        } else {
            sdUtilCalculationFade(SD_F_SHOT_I32(handle, 0x28), SD_F_SHOT_I32(handle, 8), fade_time,
                                  (Sint32 *)((Uint8 *)handle + 0x48));
            if (SD_F_SHOT_I32(handle, 0x48) == 0) {
                SD_F_SHOT_I32(handle, 0x28) = SD_F_SHOT_I32(handle, 8);
            } else {
                SD_F_SHOT_I32(handle, 0x28) += SD_F_SHOT_I32(handle, 0x48);
            }
        }
        if (err == 0) {
            lev = SD_F_SHOT_I32(handle, 0x28);
            if (lev < 0) lev += 0xFF;
            err = sdDrvShotSetPan((Uint8 *)handle, lev >> 8);
        }
    }
    if (err) sdSysErrTrap((void *)0x8C063A58, err);
    return err;
}

/* 8C063B70: sets a one-shot port's volume (0 to 127, the level as the pan's) at once or faded over fade_time, as
   sdShotSetPan (the record's +4, +0x24, +0x44) */
SDE_ERR sdShotSetVol(SDSHOT handle, Sint8 vol, Sint32 fade_time)
{
    SDE_ERR err = 0;
    Sint32 lev;

    if (sd_state == 0) {
        err = SDE_ERR_NO_INIT;
    } else if (handle == 0) {
        err = SDE_ERR_HANDLE_NULL;
    } else {
        SD_F_SHOT_I32(handle, 4) = (Sint32)vol << 8;
        if (fade_time == 0) {
            SD_F_SHOT_I32(handle, 0x24) = SD_F_SHOT_I32(handle, 4);
            SD_F_SHOT_I32(handle, 0x44) = 0;
        } else if (fade_time < 0) {
            err = SDE_ERR_PRM_OVER_RANGE;
        } else {
            sdUtilCalculationFade(SD_F_SHOT_I32(handle, 0x24), SD_F_SHOT_I32(handle, 4), fade_time,
                                  (Sint32 *)((Uint8 *)handle + 0x44));
            if (SD_F_SHOT_I32(handle, 0x44) == 0) {
                SD_F_SHOT_I32(handle, 0x24) = SD_F_SHOT_I32(handle, 4);
            } else {
                SD_F_SHOT_I32(handle, 0x24) += SD_F_SHOT_I32(handle, 0x44);
            }
        }
        if (err == 0) {
            lev = SD_F_SHOT_I32(handle, 0x24);
            if (lev < 0) lev += 0xFF;
            err = sdDrvShotSetVol((Uint8 *)handle, lev >> 8);
        }
    }
    if (err) sdSysErrTrap((void *)0x8C063B70, err);
    return err;
}
