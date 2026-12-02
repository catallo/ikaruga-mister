/* sd_g_pstm_play.c: starting a PCM stream (Sega's sg_sd2: sdPstmPlay) and the frequency's base note and fine tune
   the driver takes (sdPstmCalcHzToBaseNote). */
#include "sd_g_pstm.h"

/* 8C0621A0: a frequency (Hz) as a base note and a fine tune: the log2 of 1411200 / hz, times 3072, truncated. The fine
   tune is its negative (a byte); the base note is the byte above the value's low byte, with 127 added first (and 255
   more when that is negative, so the byte is rounded the way the driver takes it). Always 0 */
Sint32 sdPstmCalcHzToBaseNote(Uint8 *base, Sint8 *fine, Float hz)
{
    Float a, b;
    Sint32 n, v;

    *fine = 0;
    *base = 0;
    a = sd_log10_checked(1411200.0f / hz);
    b = sd_log10_checked(2.0f);
    n = (Sint32)((a / b) * 3072.0f);
    v = n + 127;
    if (v < 0) v = n + 127 + 255;
    *base = (Uint8)(v >> 8);
    *fine = (Sint8)(-n);
    return 0;
}

/* 8C061FA4: a stream starts: its note (sdPstmCalcHzToBaseNote of hz) is computed, its mode and frequency are kept, and for
   each of its slots the play command 0x21 goes through the queue, with the slot's bytes, its bank and parameters, and its
   pitch (-1: none, then the default byte 0x80). A slot's flag is cleared when its command is queued. NO_INIT without the
   state, HANDLE_NULL for a null handle; 0x3000001 for more than four slots or a mode that is not 0, 1 or 2 (both go to the
   trap, after the queue's error stops the slots) */
Sint32 sdPstmPlay(Sint8 *h, Sint32 mode, Uint16 hz)
{
    Sint32 err = 0;
    Uint8 base, bits;
    Sint8 fine;
    SdPstmPort *p;
    SdPstmSlotPrm *a;
    Sint32 i;

    if (sd_state == 0) {
        err = 0xD000001;
    } else if (h == 0) {
        err = 0x7000103;
    } else {
        sdPstmCalcHzToBaseNote(&base, &fine, (Float)hz);
        p = SD_G_PORT(h);
        p->mode = mode;
        p->hz = hz;
        if (p->num > 4) {
            err = 0x3000001;
        } else if (mode != 0 && mode != 1 && mode != 2) {
            err = 0x3000001;
        } else {
            bits = (mode == 1) ? 0 : (mode == 0) ? 0x10 : 0x30;
            for (i = 0; i < p->num; i++) {
                a = &p->prm_a[i];
                sd_pstm_cmd_play.id = 0x21;
                sd_pstm_cmd_play.arg[0] = (Uint8)(p->slot[i] | bits);
                sd_pstm_cmd_play.arg[1] = p->bank[i];
                sd_pstm_cmd_play.arg[2] = (Uint8)(a->p00 << 1);
                sd_pstm_cmd_play.arg[3] = (Uint8)a->p04;
                sd_pstm_cmd_play.arg[4] = base;
                sd_pstm_cmd_play.arg[5] = (Uint8)fine;
                sd_pstm_cmd_play.arg[6] = (Uint8)a->p08;
                sd_pstm_cmd_play.arg[7] = (Uint8)a->p10;
                sd_pstm_cmd_play.arg[8] = (Uint8)a->p14;
                sd_pstm_cmd_play.arg[9] = 0;
                if (p->pitch[i] == -1) {
                    sd_pstm_cmd_play.arg[10] = 0;
                    sd_pstm_cmd_play.arg[11] = 0;
                    sd_pstm_cmd_play.arg[12] = 0x80;
                } else {
                    sd_pstm_cmd_play.arg[10] = (Uint8)p->pitch[i];
                    sd_pstm_cmd_play.arg[11] = (Uint8)(p->pitch[i] >> 8);
                    sd_pstm_cmd_play.arg[12] = p->unk_214[i];
                }
                err = FUN_8c05eb6c(&sd_pstm_cmd_play);
                if (err) break;
                p->st228[i] = 0;
            }
        }
    }
    if (err) sdSysErrTrap((void *)0x8C061FA4, err);
    return err;
}
