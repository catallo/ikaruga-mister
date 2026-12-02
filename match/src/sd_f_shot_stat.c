/* sd_f_shot_stat.c: a one-shot port's status (Sega's sg_sd2: sdShotGetStat), read through the field readers of
   sd_f_shot_get.c. */
#include "sd_f_shot.h"

/* 8C0633F0: the status of a one-shot port into shot_stat (SDS_SHOT_STAT, sg_sd.h): its reserved words are cleared, then
   each field is read by its reader (the error, the flags, the volume, the pan, the pitch, the FX input level, the direct
   level, the current address and the total sample frames). NO_INIT without the library's state, HANDLE_NULL for a null
   handle, PTR_NULL for a null status. The error goes to the trap */
SDE_ERR sdShotGetStat(SDSHOT handle, SDS_SHOT_STAT *shot_stat)
{
    SDE_ERR err = 0;

    if (sd_state == 0) {
        err = SDE_ERR_NO_INIT;
    } else if (handle == 0) {
        err = SDE_ERR_HANDLE_NULL;
    } else if (shot_stat == 0) {
        err = SDE_ERR_PTR_NULL;
    } else {
        shot_stat->rsv = 0;
        shot_stat->rsv2 = 0;
        sdShotGetErr(handle, &shot_stat->m_Err);
        sdShotGetFlg(handle, &shot_stat->m_Flg);
        sdShotGetVol(handle, &shot_stat->m_Vol);
        sdShotGetPan(handle, &shot_stat->m_Pan);
        sdShotGetPitch(handle, &shot_stat->m_Pitch);
        sdShotGetFxInLev(handle, &shot_stat->m_FxInLev);
        sdShotGetDrctLev(handle, &shot_stat->m_DrctLev);
        sdShotGetCurAdr(handle, &shot_stat->m_CurAdr);
        sdShotGetTotalSmpFrame(handle, &shot_stat->m_TotalSmpFrame);
    }
    if (err) sdSysErrTrap((void *)0x8C0633F0, err);
    return err;
}
