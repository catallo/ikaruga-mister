/* sd_h_pstm_server.c: the PCM stream ports' server (Sega's sg_sd2: sdPstmServer), run each sound frame. For each port
   whose flag (+0x20CC of the PSTM area, 16 ports 0x70 bytes apart) is 1: the sound memory's part of the server
   (sdPstmOnMemServer, whose error ends the server), then for each of the port's slots (its count at +8, signed) the
   volume, the pan and the pitch are moved on by their steps. A step going down stops at a target at or above the
   current value (and the value is the target), one going up at a target at or below it. When the value's top byte
   changes, the driver is sent the new top byte (the value divided by 256, rounded towards zero), and its answer is not
   read. A server error goes to the trap. */
#include "sd_h_pstm.h"

/* 8C062398: the server. NO_INIT without the library's state. The error goes to the trap */
SDE_ERR sdPstmServer(void)
{
    SDE_ERR err = 0;
    Uint8 *work, *rec;
    Uint32 i, work_off = 0, rec_off = 0;
    Sint32 j;
    Uint32 old;

    if (sd_state == 0) {
        err = SDE_ERR_NO_INIT;
    } else {
        for (i = 0; i < 0x700; i += 0x70) {
            if (SD_H_I32(SD_H_PSTM_AREA(), 0x20CC + i) == 1) {
                work = SD_H_PSTM_AREA() + 0x2060 + work_off;
                rec = *(Uint8 **)((Uint8 *)sd_state + 4) + rec_off;
                err = sdPstmOnMemServer(work);
                if (err != 0) break;
                for (j = 0; j < SD_H_S8(rec, 8); j++) {
                    /* the volume */
                    if (SD_H_STEP(rec, j, 0) != 0) {
                        old = SD_H_CUR(rec, j, 0);
                        SD_H_CUR(rec, j, 0) += SD_H_STEP(rec, j, 0);
                        if (SD_H_STEP(rec, j, 0) < 0 && SD_H_CUR(rec, j, 0) <= SD_H_TGT(rec, j, 0)) {
                            SD_H_STEP(rec, j, 0) = 0;
                            SD_H_CUR(rec, j, 0) = SD_H_TGT(rec, j, 0);
                        }
                        if (SD_H_STEP(rec, j, 0) > 0 && SD_H_TGT(rec, j, 0) <= SD_H_CUR(rec, j, 0)) {
                            SD_H_STEP(rec, j, 0) = 0;
                            SD_H_CUR(rec, j, 0) = SD_H_TGT(rec, j, 0);
                        }
                        if ((old & 0xFFFFFF00u) != ((Uint32)SD_H_CUR(rec, j, 0) & 0xFFFFFF00u)) {
                            sdDrvPstmSetVol((Sint8 *)work, (Sint8)j, (Sint8)(SD_H_CUR(rec, j, 0) / 256));
                        }
                    }
                    /* the pan */
                    if (SD_H_STEP(rec, j, 4) != 0) {
                        old = SD_H_CUR(rec, j, 4);
                        SD_H_CUR(rec, j, 4) += SD_H_STEP(rec, j, 4);
                        if (SD_H_STEP(rec, j, 4) < 0 && SD_H_CUR(rec, j, 4) <= SD_H_TGT(rec, j, 4)) {
                            SD_H_STEP(rec, j, 4) = 0;
                            SD_H_CUR(rec, j, 4) = SD_H_TGT(rec, j, 4);
                        }
                        if (SD_H_STEP(rec, j, 4) > 0 && SD_H_TGT(rec, j, 4) <= SD_H_CUR(rec, j, 4)) {
                            SD_H_STEP(rec, j, 4) = 0;
                            SD_H_CUR(rec, j, 4) = SD_H_TGT(rec, j, 4);
                        }
                        if ((old & 0xFFFFFF00u) != ((Uint32)SD_H_CUR(rec, j, 4) & 0xFFFFFF00u)) {
                            sdDrvPstmSetPan((Sint8 *)work, (Sint8)j, (Sint8)(SD_H_CUR(rec, j, 4) / 256));
                        }
                    }
                    /* the pitch */
                    if (SD_H_STEP(rec, j, 0x18) != 0) {
                        old = SD_H_CUR(rec, j, 0x18);
                        SD_H_CUR(rec, j, 0x18) += SD_H_STEP(rec, j, 0x18);
                        if (SD_H_STEP(rec, j, 0x18) < 0 && SD_H_CUR(rec, j, 0x18) <= SD_H_TGT(rec, j, 0x18)) {
                            SD_H_STEP(rec, j, 0x18) = 0;
                            SD_H_CUR(rec, j, 0x18) = SD_H_TGT(rec, j, 0x18);
                        }
                        if (SD_H_STEP(rec, j, 0x18) > 0 && SD_H_TGT(rec, j, 0x18) <= SD_H_CUR(rec, j, 0x18)) {
                            SD_H_STEP(rec, j, 0x18) = 0;
                            SD_H_CUR(rec, j, 0x18) = SD_H_TGT(rec, j, 0x18);
                        }
                        if ((old & 0xFFFFFF00u) != ((Uint32)SD_H_CUR(rec, j, 0x18) & 0xFFFFFF00u)) {
                            sdDrvPstmSetPitch((Sint8 *)work, (Sint8)j, (Sint16)(SD_H_CUR(rec, j, 0x18) / 256));
                        }
                    }
                }
            }
            rec_off += SD_H_PSTM_PORT_SZ;
            work_off += SD_H_PSTM_WORK_SZ;
        }
    }
    if (err) sdSysErrTrap((void *)0x8C062398, err);
    return err;
}
