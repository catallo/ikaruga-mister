/* sd_j_seg.c: the first transfer of a bank segment (FUN_8c05d774: a memory block's user set, checked as a bank when it
   is one, given to the segment's memory block and transferred) and the transfer callback of the MLT download
   (mlt_download_ex_cb, 8C06138C: the next piece of the segment, or the next segment, of the download in the state).
   The callbacks' return is the SR they leave (SD_J_IMASK_RET). The interrupt mask is set while they run. */
#include "sd_j_seg.h"

/* mlt_download_ex_cb's own address, which it passes again for the next piece: the game's on the SH-4 (the test compares
   the value), the C function natively (that address holds no code that runs there) */
#ifdef __MWERKS__
#define MLT_CB ((void *)0x8C06138C)
#else
#define MLT_CB ((void *)mlt_download_ex_cb)
#endif
#ifndef __MWERKS__
Uint32 sdBankDownloadExCallback(Sint32 *param_1);   /* 8C05D9A8, sd_l_dlcb.c: the bank download's callback, by name natively */
#endif

/* the state's download fields, by offset (sd_state, 8C12E430) */
#define SD_J_W(off)  (*(Sint32 *)((Uint8 *)sd_state + (off)))

/* 8C05D774: starts the transfer of a bank segment (the handle's user set, the segment's type and number). An error
   (the state not started, a null handle, the sound memory block too small, a segment busy, a bank of another type or
   number) goes to the trap. The check sum of the data is made; the transfer is started on the state's download
   handle (+0x438), and with a callback of -1 the caller waits (sdMemBlkServer) until the handle's state is 1. */
Sint32 FUN_8c05d774(SdMemBlk *handle, Sint32 type, Sint8 num)
{
    Uint32 im;
    SD_J_SR_DECL;
    Sint32 err = 0;
    Uint8 *data;                /* local_50: the user set's buffer (the getter sets it) */
    Sint32 size;                /* local_54: the user set's size */
    void *cb, *cb_arg;          /* local_34: the user set's callback, -1 to wait */
    Sint32 is_hdr;             /* local_38: 1 when the data is a bank with a header, 0 when it is a rest of one */
    Sint32 map_ptr;            /* local_40: the sound memory block's address */
    Sint32 map_sz;              /* local_3c: its size */
    Sint32 stat;                /* local_44: the handle's state */
    Sint32 loop_stat;           /* local_4c: the handle's state while waiting */
    Sint32 cap;                 /* the state's transfer limit (+0x460), then the size transferred (uVar4) */
    Sint32 rem;

    SD_A_IMASK_MAX(im);
    if (sd_state == 0) {
        err = 0xD000001;
    } else if (handle == 0) {
        err = 0x7000103;
    } else {
        cap = SD_J_W(0x460);
        sdMemBlkGetUserSetPtr(handle, (void **)&data);
        sdMemBlkGetUserSetSz(handle, (Uint32 *)&size);
        sdMemBlkGetUserSetCallback(handle, &cb, &cb_arg);
        sdBankIsHeader(data, &is_hdr);
        SD_J_W(0x43C) = (Sint32)data;
        SD_J_W(0x450) = size;
        SD_J_W(0x45C) = (Sint32)handle;
        if (is_hdr == 1) {
            err = sdSndMemBlockGetMap(type, num, &map_ptr, &map_sz);
            if (!(map_sz >= *(Sint32 *)(data + 8))) {
                err = 0x9000005;
                goto end;
            }
            if (SD_J_W(0x45C) != 0) {
                if (SD_J_W(0x45C) != -1) {
                    sdMemBlkGetStat((SdMemBlk *)SD_J_W(0x45C), &stat);
                    if (stat == 2) {
                        err = 0x6000001;
                        goto end;
                    }
                }
            }
            SD_J_W(0x440) = type;
            SD_J_W(0x444) = *(Sint32 *)(data + 8);
            SD_J_W(0x448) = num;
            SD_J_W(0x44C) = map_ptr;
            SD_J_W(0x454) = 0;
            SD_J_W(0x458) = 0;
            /* the transfer's size: the smallest of the state's limit, the user set's size and the bank's size */
            if (cap >= size) cap = size;
            if (cap >= *(Sint32 *)(data + 8)) cap = *(Sint32 *)(data + 8);
            sdBankDownloadCalculateCheckSum(data + 4, cap - 4);
            /* rounded up to 32 bytes when it is not a multiple (the sign is the remainder's, as the game's) */
            rem = cap >= 0 ? (cap & 31) : -((-cap) & 31);
            if (rem != 0) cap = (cap + 31) & 0x7FFFFFE0;
        } else if (is_hdr == 0) {
            if (SD_J_W(0x440) != type) {
                err = 0x9000001;
                goto end;
            }
            if (SD_J_W(0x448) != (Sint32)num) {
                err = 0x9000004;
                goto end;
            }
            if (cap >= size) cap = size;
            sdBankDownloadCalculateCheckSum(data, cap);
        }
        SD_J_W(0x45C) = (Sint32)handle;
        sdMemBlkSetStat(handle, 2);
        /* the bank download's callback, sdBankDownloadExCallback (8C05D9A8, sd_l_dlcb.c): by its address on the SH-4, as
           the game passes it (the test compares the value); by name natively, where that address holds no code that runs */
#ifdef __MWERKS__
        sdMemBlkSetPrm((SdMemBlk *)SD_J_W(0x438), data, cap, (void *)0x8C05D9A8, (void *)((Uint8 *)sd_state + 0x438));
#else
        sdMemBlkSetPrm((SdMemBlk *)SD_J_W(0x438), data, cap, (void *)sdBankDownloadExCallback, (void *)((Uint8 *)sd_state + 0x438));
#endif
        sdMemBlkTransfer((SdMemBlk *)SD_J_W(0x438), SD_J_W(0x44C));
        if (cb == (void *)-1) {
            do {
                sdMemBlkServer();
                sdMemBlkGetStat((SdMemBlk *)SD_J_W(0x45C), &loop_stat);
            } while (loop_stat != 1);
        }
    }
end:
    SD_J_IMASK_SET(im);
    if (err != 0) sdSysErrTrap(FUN_8c05d774, err);
    return err;
}

/* 8C06138C: the MLT download's transfer callback (its argument is the state's download record at +0x464: the
   segment's handle, the bytes still to do, the count of segments, the segment's index, its type and number, the
   current segment's bytes to do, the MLT's handle, then the segment table at +0x484). The bytes the block has
   transferred are taken off; the next piece of the segment is started, or the next segment that has data (its
   type, number and size are set in the record), or the download is finished (sdMltDownloadExFinish). Returns the SR
   it leaves. */
Uint32 mlt_download_ex_cb(Sint32 *arg)
{
    Uint32 im;
    SD_J_SR_DECL;
    Uint32 sr;
    void *mlt_ptr;              /* the MLT handle's user set buffer (unused) */
    Uint32 mlt_sz;              /* its size (unused) */
    Uint8 *seg_ptr;             /* the segment's user set buffer: the data the block took */
    Sint32 seg_sz;              /* the segment's user set size: the bytes the block took */
    Sint32 n;                   /* the next transfer's size */
    Sint32 i;                   /* the segment index */
    Sint32 *seg;                /* the segment table entry */

    SD_A_IMASK_MAX(im);
    sdMemBlkGetUserSetPtr((SdMemBlk *)arg[7], &mlt_ptr);
    sdMemBlkGetUserSetSz((SdMemBlk *)arg[7], &mlt_sz);
    sdMemBlkGetUserSetPtr((SdMemBlk *)arg[0], (void **)&seg_ptr);
    sdMemBlkGetUserSetSz((SdMemBlk *)arg[0], (Uint32 *)&seg_sz);
    arg[6] -= seg_sz;
    arg[1] -= seg_sz;
    if (arg[1] <= 0) {
        sdMltDownloadExFinish();
    } else if (arg[6] != 0) {
        /* the current segment still has bytes: the next piece of it */
        n = arg[1] >= arg[6] ? arg[6] : arg[1];
        sdMemBlkSetPrm((SdMemBlk *)arg[0], seg_ptr + seg_sz, n, MLT_CB, arg);
        FUN_8c05d774((SdMemBlk *)arg[0], arg[4], arg[5]);
    } else {
        /* the segment is done: the next one with data (the index counts up; past the count, the download is done) */
        for (;;) {
            i = ++arg[3];
            if (i > arg[2]) break;
            seg = arg + 8 + i * 8;                  /* the table at +0x20 bytes, 0x20 bytes an entry */
            if (seg[4] > 0) {
                arg[4] = seg[0];
                arg[5] = seg[1];
                arg[6] = seg[5];
                n = arg[1] >= arg[6] ? arg[6] : arg[1];
                sdMemBlkSetPrm((SdMemBlk *)arg[0], seg_ptr + seg_sz, n, MLT_CB, arg);
                FUN_8c05d774((SdMemBlk *)arg[0], arg[4], arg[5]);
                break;
            }
            if (!(arg[2] > arg[3])) {
                sdMltDownloadExFinish();
                goto restore;
            }
        }
        /* the tail of the search: the count not past the index is the end of the MLT: the download is finished */
        if (!(arg[2] > arg[3])) sdMltDownloadExFinish();
    }
restore:
    SD_J_IMASK_RET(im, sr);
    return sr;
}
