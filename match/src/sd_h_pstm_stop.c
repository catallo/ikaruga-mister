/* sd_h_pstm_stop.c: stopping a PCM stream port (Sega's sg_sd2: sdPstmStop, sdPstmStopWrk). sdPstmStop queues the stop
   command of each of the port's slots (word 0x22, then the slot number) and, when none was refused, stops the port's work
   (sdPstmStopWrk). sdPstmStopWrk stops the port on the sound memory (sdPstmOnMemStop) when the port is there, and marks
   each slot of the port stopped: its stop flag set, its position and count cleared. */
#include "sd_h_pstm.h"

/* 8C062B10: the port's stop. NO_INIT without the library's state, HANDLE_NULL for a null handle. A command refused
   stops the rest (the work is not stopped then). The error goes to the trap */
SDE_ERR sdPstmStop(SDPSTM handle)
{
    SDE_ERR err = 0;
    Uint8 *rec;
    Sint32 i, n;

    if (sd_state == 0) {
        err = SDE_ERR_NO_INIT;
    } else if (handle == 0) {
        err = SDE_ERR_HANDLE_NULL;
    } else {
        rec = SD_H_PSTM_REC(*(Sint8 *)handle);
        n = SD_H_S8(rec, 9);
        for (i = 0; i < n; i++) {
            DAT_8c12e510.id = 0x22;
            DAT_8c12e510.slot = SD_H_S8(rec, 0x21C + i);
            err = FUN_8c05eb6c(&DAT_8c12e510);
            if (err != 0) break;
        }
        if (err == 0) sdPstmStopWrk(handle);
    }
    if (err) sdSysErrTrap((void *)0x8C062B10, err);
    return err;
}

/* 8C062BC4: the port's work stopped: on the sound memory (its +0x264 is 1), sdPstmOnMemStop; then each of the port's
   slots (its count at +8) has its stop flag (+0x228) set and its position (+0x238) and count (+0x248) cleared. NO_INIT
   and HANDLE_NULL as sdPstmStop; the error goes to the trap (under sdPstmStop's address) */
SDE_ERR sdPstmStopWrk(SDPSTM handle)
{
    SDE_ERR err = 0;
    Uint8 *rec;
    Sint32 i, n;

    if (sd_state == 0) {
        err = SDE_ERR_NO_INIT;
    } else if (handle == 0) {
        err = SDE_ERR_HANDLE_NULL;
    } else {
        rec = SD_H_PSTM_REC(*(Sint8 *)handle);
        n = SD_H_S8(rec, 8);
        if (SD_H_I32(rec, 0x264) == 1) sdPstmOnMemStop(handle);
        for (i = 0; i < n; i++) {
            SD_H_I32(rec, 0x228 + 4 * i) = 1;
            SD_H_I32(rec, 0x238 + 4 * i) = 0;
            SD_H_I32(rec, 0x248 + 4 * i) = 0;
        }
    }
    if (err) sdSysErrTrap((void *)0x8C062B10, err);
    return err;
}
