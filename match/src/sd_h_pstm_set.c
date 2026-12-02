/* sd_h_pstm_set.c: a PCM stream port's pan, pitch and volume (Sega's sg_sd2: sdPstmSetPan, sdPstmSetPitch, sdPstmSetVol).
   The target slot (-1 for every slot) takes the new value, shifted up 8 bits, as its target; a fade time of 0 sets the
   current value at once, a fade moves it by sdUtilCalculationFade's step. The current value (the top byte, a negative one
   rounded up first) goes to the driver for the slot. An error goes to the trap. */
#include "sd_h_pstm.h"

/* 8C0626D0: the port's pan. NO_INIT without the library's state, HANDLE_NULL for a null handle, PRM_OVER_RANGE for a
   slot out of range (not -1, and not below the port's slot count) or a negative fade time (the slot's target is set
   already) */
SDE_ERR sdPstmSetPan(SDPSTM handle, const Sint8 target_slot, const Sint8 pan, const Sint32 fade_time)
{
    SDE_ERR err = 0;
    Uint8 *rec;
    Sint32 i, v, cur;

    if (sd_state == 0) {
        err = SDE_ERR_NO_INIT;
    } else if (handle == 0) {
        err = SDE_ERR_HANDLE_NULL;
    } else {
        rec = SD_H_PSTM_REC(*(Sint8 *)handle);
        if (target_slot != -1 && (target_slot < 0 || target_slot >= SD_H_S8(rec, 9))) {
            err = SDE_ERR_PRM_OVER_RANGE;
        } else {
            v = (Sint32)pan << 8;
            for (i = 0; i < 4; i++) {
                if (target_slot == i || target_slot == -1) {
                    SD_H_TGT(rec, i, 4) = v;
                    if (fade_time == 0) {
                        SD_H_CUR(rec, i, 4) = SD_H_TGT(rec, i, 4);
                        SD_H_STEP(rec, i, 4) = 0;
                    } else if (fade_time < 0) {
                        err = SDE_ERR_PRM_OVER_RANGE;
                        break;
                    } else {
                        sdUtilCalculationFade(SD_H_CUR(rec, i, 4), SD_H_TGT(rec, i, 4), fade_time, &SD_H_STEP(rec, i, 4));
                        if (SD_H_STEP(rec, i, 4) == 0) {
                            SD_H_CUR(rec, i, 4) = SD_H_TGT(rec, i, 4);
                        } else {
                            SD_H_CUR(rec, i, 4) += SD_H_STEP(rec, i, 4);
                        }
                    }
                    cur = SD_H_CUR(rec, i, 4);
                    if (cur < 0) cur += 0xFF;
                    err = sdDrvPstmSetPan((Sint8 *)handle, (Sint8)i, (Sint8)(cur >> 8));
                    if (err != 0) break;
                }
            }
        }
    }
    if (err) sdSysErrTrap((void *)0x8C0626D0, err);
    return err;
}

/* 8C06283C: the port's pitch (a 16-bit value, shifted up 8 bits). NO_INIT without the library's state, HANDLE_NULL for a
   null handle, PRM_OVER_RANGE for a negative fade time or a slot out of range (as sdPstmSetPan) */
SDE_ERR sdPstmSetPitch(SDPSTM handle, const Sint8 target_slot, const Sint16 pitch, const Sint32 fade_time)
{
    SDE_ERR err = 0;
    Uint8 *rec;
    Sint32 i, v, cur;

    if (sd_state == 0) {
        err = SDE_ERR_NO_INIT;
    } else if (handle == 0) {
        err = SDE_ERR_HANDLE_NULL;
    } else if (fade_time < 0 || (target_slot != -1 && (target_slot < 0 || target_slot >= SD_H_S8(SD_H_PSTM_REC(*(Sint8 *)handle), 9)))) {
        err = SDE_ERR_PRM_OVER_RANGE;
    } else {
        rec = SD_H_PSTM_REC(*(Sint8 *)handle);
        v = (Sint32)pitch << 8;
        for (i = 0; i < 4; i++) {
            if (target_slot == i || target_slot == -1) {
                SD_H_TGT(rec, i, 0x18) = v;
                if (fade_time == 0) {
                    SD_H_CUR(rec, i, 0x18) = SD_H_TGT(rec, i, 0x18);
                    SD_H_STEP(rec, i, 0x18) = 0;
                } else {
                    sdUtilCalculationFade(SD_H_CUR(rec, i, 0x18), SD_H_TGT(rec, i, 0x18), fade_time, &SD_H_STEP(rec, i, 0x18));
                    if (SD_H_STEP(rec, i, 0x18) == 0) {
                        SD_H_CUR(rec, i, 0x18) = SD_H_TGT(rec, i, 0x18);
                    } else {
                        SD_H_CUR(rec, i, 0x18) += SD_H_STEP(rec, i, 0x18);
                    }
                }
                cur = SD_H_CUR(rec, i, 0x18);
                if (cur < 0) cur += 0xFF;
                err = sdDrvPstmSetPitch((Sint8 *)handle, (Sint8)i, (Sint16)(cur >> 8));
                if (err != 0) break;
            }
        }
    }
    if (err) sdSysErrTrap((void *)0x8C06283C, err);
    return err;
}

/* 8C0629A8: the port's volume (shifted up 8 bits). The same as sdPstmSetPan, with the volume's fields */
SDE_ERR sdPstmSetVol(SDPSTM handle, const Sint8 target_slot, const Sint8 vol, const Sint32 fade_time)
{
    SDE_ERR err = 0;
    Uint8 *rec;
    Sint32 i, v, cur;

    if (sd_state == 0) {
        err = SDE_ERR_NO_INIT;
    } else if (handle == 0) {
        err = SDE_ERR_HANDLE_NULL;
    } else {
        rec = SD_H_PSTM_REC(*(Sint8 *)handle);
        if (target_slot != -1 && (target_slot < 0 || target_slot >= SD_H_S8(rec, 9))) {
            err = SDE_ERR_PRM_OVER_RANGE;
        } else {
            v = (Sint32)vol << 8;
            for (i = 0; i < 4; i++) {
                if (target_slot == i || target_slot == -1) {
                    SD_H_TGT(rec, i, 0) = v;
                    if (fade_time == 0) {
                        SD_H_CUR(rec, i, 0) = SD_H_TGT(rec, i, 0);
                        SD_H_STEP(rec, i, 0) = 0;
                    } else if (fade_time < 0) {
                        err = SDE_ERR_PRM_OVER_RANGE;
                        break;
                    } else {
                        sdUtilCalculationFade(SD_H_CUR(rec, i, 0), SD_H_TGT(rec, i, 0), fade_time, &SD_H_STEP(rec, i, 0));
                        if (SD_H_STEP(rec, i, 0) == 0) {
                            SD_H_CUR(rec, i, 0) = SD_H_TGT(rec, i, 0);
                        } else {
                            SD_H_CUR(rec, i, 0) += SD_H_STEP(rec, i, 0);
                        }
                    }
                    cur = SD_H_CUR(rec, i, 0);
                    if (cur < 0) cur += 0xFF;
                    err = sdDrvPstmSetVol((Sint8 *)handle, (Sint8)i, (Sint8)(cur >> 8));
                    if (err != 0) break;
                }
            }
        }
    }
    if (err) sdSysErrTrap((void *)0x8C0629A8, err);
    return err;
}
