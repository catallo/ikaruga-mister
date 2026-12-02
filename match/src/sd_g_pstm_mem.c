/* sd_g_pstm_mem.c: a PCM stream that plays from the sound memory's on-memory data (Sega's sg_sd2: sdPstmGetCurAdr,
   sdPstmIsTransferWaveData and sdPstmOnMemServer): a slot's current position in the sound memory, whether the next
   transfer of the data is due, and the server that transfers the data into each slot's memory block, plays the stream
   when it is asked to, and keeps the positions. The server masks the interrupts while it runs (the SR's IMASK). */
#include "sd_g_pstm.h"
#include "sd_a_imask.h"

/* 8C061B0C: a slot's current position (the word the sound memory holds at the slot's address, the driver's, scaled by the
   stream's mode: mode 1 doubles it, mode 2 halves it, rounded toward zero) into *cur. NO_INIT without the state,
   HANDLE_NULL for a null handle, NULL_POINTER for a null out pointer (the codes as the library shows them), and
   0x3000001 for a slot that is not one of the stream's (below 0 or the stream's count and up) */
Sint32 sdPstmGetCurAdr(Sint8 *h, Sint32 slot, Sint32 *cur)
{
    Sint32 err = 0;
    Sint32 v;
    Sint32 ptr_, sz_;
    SdPstmPort *p;

    if (sd_state == 0) {
        err = 0xD000001;
    } else if (h == 0) {
        err = 0x7000103;
    } else if (cur == 0) {
        err = 0x7000203;
    } else {
        p = SD_G_PORT(h);
        if (slot < 0 || slot >= p->num) {
            err = 0x3000001;
        } else {
            FUN_8c06409c(SD_G_U32(0x94) + 0x121C + 0x40 * (Sint8)p->slot[slot], &v);
            sdSndMemBlockGetMap(0x52535053, (Sint8)p->bank[slot], &ptr_, &sz_);
            if (p->mode == 1) {
                v = v * 2;
            } else if (p->mode == 2) {
                v = (v + (v < 0)) >> 1;
            }
            *cur = v;
        }
    }
    if (err) sdSysErrTrap((void *)0x8C061B0C, err);
    return err;
}

/* 8C061C20: whether a slot's next transfer of the on-memory data (len bytes) is due: *ok is 1 when the data it can take
   (the bank's size, at most the mode's limit, less the slot's position when the slot has started) holds len, else 0.
   For a slot that has not started, the position is the current one (sdPstmGetCurAdr). The errors as GetCurAdr's
   (NO_INIT, HANDLE_NULL, and a null *ok as 0x7000203); 0x3000001 for a started slot whose bank is too small for len */
Sint32 sdPstmIsTransferWaveData(Sint8 *h, Sint32 slot, Sint32 len, Uint32 *ok)
{
    Sint32 err = 0;
    Sint32 sz;
    Sint32 lim, cur, v;
    Sint32 ptr_;
    SdPstmPort *p;

    if (sd_state == 0) {
        err = 0xD000001;
    } else if (h == 0) {
        err = 0x7000103;
    } else if (ok == 0) {
        err = 0x7000203;
    } else {
        *ok = 0;
        p = SD_G_PORT(h);
        sdSndMemBlockGetMap(0x52535053, (Sint8)p->bank[(Sint8)slot], &ptr_, &sz);
        if (p->mode == 2) {
            lim = 0x7000;
        } else if (p->mode == 0) {
            lim = 0xF000;
        } else if (p->mode == 1) {
            lim = 0x1F000;
        } else {
            lim = 0x52535053;
        }
        if (sz > lim) sz = lim;
        if (p->st228[(Sint8)slot] == 1) {
            if (sz < len) {
                err = 0x3000001;
            } else {
                v = sz;
            }
        } else {
            sdPstmGetCurAdr(h, slot, &cur);
            if (p->pos238[(Sint8)slot] > cur) {
                v = sz - p->pos238[(Sint8)slot];
            } else {
                v = cur - p->pos238[(Sint8)slot];
            }
        }
        if (err == 0) *ok = (len <= v);
    }
    if (err) sdSysErrTrap((void *)0x8C061C20, err);
    return err;
}

/* 8C061D5C: the stream's on-memory server: when its flag is on (and its first memory block is one), the size of the
   data (its first block's user size) is compared with the first slot's position. When the data is ahead, each slot whose
   block is free (its state is not 2) and whose next transfer is due gets a chunk of the data (its block's real use is
   set to the data at the slot's position, then the transfer is started), and the position goes on; then the stream is
   played (sdPstmPlay) when asked, and the request cleared when it is made. When the data is not ahead, the positions are
   cleared (when the flag asks for it) or the stream is stopped. The interrupts are masked meanwhile. */
Sint32 sdPstmOnMemServer(Sint8 *h)
{
    Uint32 im;
    Sint32 err = 0;
    Sint32 i, sz, flag, stat;
    void *ptr;
    SdPstmPort *p;
    SdMemBlk *hb;

    SD_A_IMASK_MAX(im);
    if (sd_state == 0) {
        err = 0xD000001;
    } else if (h == 0) {
        err = 0x7000103;
    } else {
        p = SD_G_PORT(h);
        if (p->onmem == 1 && sdMemBlkCheck(p->handle[0]) == 0) {
            sdMemBlkGetUserSetSz(p->handle[0], (Uint32 *)&sz);
            if (sz > p->pos[0]) {
                for (i = 0; ; i++) {
                    if (i >= p->num) break;
                    hb = p->handle[i];
                    sdPstmIsTransferWaveData(h, i, p->chunk, (Uint32 *)&flag);
                    if (flag == 1) {
                        sdMemBlkGetStat(hb, &stat);
                        if (stat != 2) {
                            sdMemBlkGetUserSetPtr(hb, &ptr);
                            sdMemBlkSetRealUseAll(hb, (Uint8 *)ptr + p->pos[i], p->chunk, (void *)-1, 0);
                            sdPstmTransferWaveData(h, i, hb);
                            p->pos[i] += p->chunk;
                        }
                    }
                }
                if (p->play_req == 1) {
                    err = sdPstmPlay(h, p->play_mode, (Uint16)p->play_hz);
                    if (err == 0) p->play_req = 0;
                }
            } else if (p->flag26c == 1) {
                for (i = 0; ; i++) {
                    if (i >= p->num) break;
                    p->pos[i] = 0;
                }
            } else {
                sdPstmStop(h);
            }
        }
    }
    SD_A_IMASK_SET(im);
    if (err) sdSysErrTrap((void *)0x8C061D5C, err);
    return err;
}
