/* sd_f_shot_server.c: the server of the one-shot ports, run each vertical blank (Sega's sg_sd2: sdShotServer). Each
   running port's record (0x70 bytes, in the library's port table: sd_state's first word, +0x460 for the first port) takes
   one step of each fade it has: the volume (+0x44 step, +0x24 level, +0x04 target), the pan (+0x48, +0x28, +0x08) and
   the pitch (+0x5C, +0x3C, +0x1C). A fade stops at its target, and the driver is told the level (its level over 0x100)
   when the level's upper bits change. A record runs when its word at +0x6C is 1. */
#include "sd_f_shot.h"

/* a field of a port's record, as a signed word */
#define SD_F_REC_I32(r, off)  (*(Sint32 *)((Uint8 *)(r) + (off)))

/* the driver's routines of a one-shot port's level (sd_b_drv.c): the record and the level over 0x100 */
extern Sint32 sdDrvShotSetVol(Uint8 *p, Sint32 vol);
extern Sint32 sdDrvShotSetPan(Uint8 *p, Sint32 pan);
extern Sint32 sdDrvShotSetPitch(Uint8 *p, Sint32 pitch);

/* 8C063838: one step of every running port's fades; NO_INIT without the library's state (the game's routine returns that
   error in r0 too; sd2_sys.h declares the routine void, and its callers ignore the value). The error goes to the trap */
void sdShotServer(void)
{
    SDE_ERR err = 0;
    Uint32 o;
    Uint8 *rec;
    Sint32 old;

    if (sd_state == 0) {
        err = SDE_ERR_NO_INIT;
    } else {
        for (o = 0; o < 0x1C00; o += 0x70) {
            rec = *(Uint8 **)sd_state + 0x460 + o;
            if (SD_F_REC_I32(rec, 0x6C) == 1) {
                /* the volume */
                if (SD_F_REC_I32(rec, 0x44) != 0) {
                    old = SD_F_REC_I32(rec, 0x24);
                    SD_F_REC_I32(rec, 0x24) = old + SD_F_REC_I32(rec, 0x44);
                    if (SD_F_REC_I32(rec, 0x44) < 0 && SD_F_REC_I32(rec, 0x24) <= SD_F_REC_I32(rec, 4)) {
                        SD_F_REC_I32(rec, 0x44) = 0;
                        SD_F_REC_I32(rec, 0x24) = SD_F_REC_I32(rec, 4);
                    }
                    if (SD_F_REC_I32(rec, 0x44) > 0 && SD_F_REC_I32(rec, 4) <= SD_F_REC_I32(rec, 0x24)) {
                        SD_F_REC_I32(rec, 0x44) = 0;
                        SD_F_REC_I32(rec, 0x24) = SD_F_REC_I32(rec, 4);
                    }
                    if ((old & 0xFFFFFF00) != (SD_F_REC_I32(rec, 0x24) & 0xFFFFFF00)) {
                        sdDrvShotSetVol(rec, SD_F_REC_I32(rec, 0x24) / 0x100);
                    }
                }
                /* the pan */
                if (SD_F_REC_I32(rec, 0x48) != 0) {
                    old = SD_F_REC_I32(rec, 0x28);
                    SD_F_REC_I32(rec, 0x28) = old + SD_F_REC_I32(rec, 0x48);
                    if (SD_F_REC_I32(rec, 0x48) < 0 && SD_F_REC_I32(rec, 0x28) <= SD_F_REC_I32(rec, 8)) {
                        SD_F_REC_I32(rec, 0x48) = 0;
                        SD_F_REC_I32(rec, 0x28) = SD_F_REC_I32(rec, 8);
                    }
                    if (SD_F_REC_I32(rec, 0x48) > 0 && SD_F_REC_I32(rec, 8) <= SD_F_REC_I32(rec, 0x28)) {
                        SD_F_REC_I32(rec, 0x48) = 0;
                        SD_F_REC_I32(rec, 0x28) = SD_F_REC_I32(rec, 8);
                    }
                    if ((old & 0xFFFFFF00) != (SD_F_REC_I32(rec, 0x28) & 0xFFFFFF00)) {
                        sdDrvShotSetPan(rec, SD_F_REC_I32(rec, 0x28) / 0x100);
                    }
                }
                /* the pitch */
                if (SD_F_REC_I32(rec, 0x5C) != 0) {
                    old = SD_F_REC_I32(rec, 0x3C);
                    SD_F_REC_I32(rec, 0x3C) = old + SD_F_REC_I32(rec, 0x5C);
                    if (SD_F_REC_I32(rec, 0x5C) < 0 && SD_F_REC_I32(rec, 0x3C) <= SD_F_REC_I32(rec, 0x1C)) {
                        SD_F_REC_I32(rec, 0x5C) = 0;
                        SD_F_REC_I32(rec, 0x3C) = SD_F_REC_I32(rec, 0x1C);
                    }
                    if (SD_F_REC_I32(rec, 0x5C) > 0 && SD_F_REC_I32(rec, 0x1C) <= SD_F_REC_I32(rec, 0x3C)) {
                        SD_F_REC_I32(rec, 0x5C) = 0;
                        SD_F_REC_I32(rec, 0x3C) = SD_F_REC_I32(rec, 0x1C);
                    }
                    if ((old & 0xFFFFFF00) != (SD_F_REC_I32(rec, 0x3C) & 0xFFFFFF00)) {
                        sdDrvShotSetPitch(rec, SD_F_REC_I32(rec, 0x3C) / 0x100);
                    }
                }
            }
        }
    }
    if (err) sdSysErrTrap((void *)0x8C063838, err);
}
