/* sd_e_mlt.c: the sound library's multi-unit (MLT) download (Sega's sg_sd2): a handle's mode, and sdMltDownloadEx,
   which starts the download of a memory block's data through mlt_download_ex_work (8C0611AC). The errors go to
   the library's trap (sdSysErrTrap). */
#include "sd_e_mlt.h"
#ifndef __MWERKS__
Uint32 mlt_download_ex_cb(Sint32 *arg);   /* 8C06138C, sd_j_seg.c: the download's callback, by name natively */
#endif

/* the library's routines this file calls, not in the headers above: the memory block's user set (names_sdk.tsv) and
   the first transfer of a segment (FUN_8c05d774, the transfer's start: the handle, the segment's type and number) */
extern SDE_ERR sdMemBlkGetUserSetPtr(SDMEMBLK handle, void **ptr);
extern SDE_ERR sdMemBlkGetUserSetSz(SDMEMBLK handle, Sint32 *sz);
extern SDE_ERR sdMemBlkGetUserSetCallback(SDMEMBLK handle, Sint32 *cb, Sint32 *cb_arg);
extern SDE_ERR sdMemBlkSetStat(SDMEMBLK handle, Sint32 stat);
extern SDE_ERR sdMemBlkExecuteUserSetCallback(SDMEMBLK handle);
extern SDE_ERR sdMltDownloadExFinish(void);
extern SDE_ERR FUN_8c05d774(SDMEMBLK handle, Sint32 type, Sint32 num);
extern void *memcpy();
extern Sint32 DAT_8c12e4e4;             /* 8C12E4E4: the memory block's status, read while the caller waits */

#define ST32(off)  (*(Sint32 *)((Uint8 *)sd_state + (off)))
#define MLT_MAGIC  0x544C4D53            /* the MLT header's first word */

/* 8C061068: sets the handle's mode field (+0x68) to 0 or 1; NO_INIT without the library, HANDLE_NULL for a null
   handle, PRM_ILLEGAL_VALUE for any other mode. The error goes to the trap, with this routine's address. */
SDE_ERR mlt_set_mode(Uint8 *handle, Sint32 mode)
{
    SDE_ERR err = 0;

    if (sd_state == 0) {
        err = SDE_ERR_NO_INIT;
    } else if (handle == 0) {
        err = SDE_ERR_HANDLE_NULL;
    } else if (mode == 1 || mode == 0) {
        *(Sint32 *)(handle + 0x68) = mode;
    } else {
        err = SDE_ERR_PRM_ILLEGAL_VALUE;
    }
    if (err) sdSysErrTrap((void *)0x8C061068, err);
    return err;
}

/* 8C061180: sdMltDownloadEx(handle): the download of the memory block's data, by mlt_download_ex_work; its error,
   if any, goes to the trap. The handle is passed on as it came. */
SDE_ERR sdMltDownloadEx(SDMEMBLK handle)
{
    SDE_ERR err = mlt_download_ex_work(handle);

    if (err) sdSysErrTrap((void *)0x8C061180, err);
    return err;
}

/* 8C0611AC: the work of sdMltDownloadEx. The handle's data is either an MLT (its first word is the magic: a count of
   segments, at most 64, then the table, then the body) or a body alone. The segments are copied into the state
   (+0x484) and their sound memory blocks allocated; the state's download fields (+0x464 to +0x47C) are then set and
   the first segment still to download is started (FUN_8c05d774), with the memory block set to take its body. With no
   segment left the download is finished (sdMltDownloadExFinish). The callback -1 means the caller waits until the
   block's status is 1. The interrupt mask is set while it runs and put back at the end. The error goes to the trap. */
SDE_ERR mlt_download_ex_work(SDMEMBLK handle)
{
    Uint32 im;
    SDE_ERR err = 0;
    Sint32 *data;                       /* local_30: the handle's data (the MLT's header, or the body) */
    Sint32 *body;                       /* piVar5: where the body starts */
    Sint32 size;                        /* local_34: the bytes of the body still to do */
    Sint32 cb_func;                     /* local_2c: the block's callback, -1 for a wait */
    Sint32 cb_arg;
    MLT_SEG *seg;
    Sint32 i;
    Sint32 n;                           /* the transfer's size: the segment's, or the body's when it is less */
    Uint8 *st;

    SD2_IMASK_MAX(im);
    if (handle == 0) err = SDE_ERR_HANDLE_NULL;
    sdMemBlkGetUserSetPtr(handle, (void **)&data);
    sdMemBlkGetUserSetSz(handle, &size);
    sdMemBlkGetUserSetCallback(handle, &cb_func, &cb_arg);
    st = (Uint8 *)sd_state;
    *(SDMEMBLK *)(st + 0x480) = handle;
    body = data;
    if (data[0] == MLT_MAGIC) {
        if (data[2] > 0x40) {
            err = SDE_ERR_PRM_OVER_RANGE;
            goto end;
        }
        body = data + 8;
        memcpy(st + 0x484, body, data[2] << 5);
        seg = (MLT_SEG *)body;
        for (i = 0; i < data[2]; i++) {
            if (seg[i].alloc_sz >= 0) {
                err = sdSndMemBlockAllocate(seg[i].type, seg[i].num, (Sint32)seg[i].alloc_ptr, seg[i].alloc_sz);
                if (err) goto end;
            }
        }
        ST32(0x46C) = data[2];
        ST32(0x470) = 0;
        ST32(0x47C) = 0;
        size = size - (data[2] * 0x20 + 0x20);
        body = body + data[2] * 8;
        if (size <= 0) goto end;
    }
    ST32(0x468) = size;
    if (ST32(0x47C) == 0) {
        while (ST32(0x470) <= ST32(0x46C)) {
            MLT_SEG *e = (MLT_SEG *)(st + 0x484 + ST32(0x470) * 0x20);
            if (e->dl_flag > 0) {
                ST32(0x474) = e->type;
                ST32(0x478) = e->num;
                ST32(0x47C) = e->dl_size;
                break;
            }
            ST32(0x470) = ST32(0x470) + 1;
        }
        if (ST32(0x46C) > ST32(0x470)) goto transfer;
        sdMltDownloadExFinish();
        goto end;
    }
transfer:
    sdMemBlkSetStat(handle, 2);
    if (size >= ST32(0x47C)) n = ST32(0x47C);
    else n = size;
    /* the download's callback, mlt_download_ex_cb (8C06138C, sd_j_seg.c): by its address on the SH-4, as the game
       passes it (the test compares the value); by name natively, where that address holds no code that runs */
#ifdef __MWERKS__
    sdMemBlkSetPrm(*(SDMEMBLK *)(st + 0x464), body, n, (SD_MEMBLK_CALLBACK_FUNC)0x8C06138C, st + 0x464);
#else
    sdMemBlkSetPrm(*(SDMEMBLK *)(st + 0x464), body, n, (SD_MEMBLK_CALLBACK_FUNC)mlt_download_ex_cb, st + 0x464);
#endif
    err = FUN_8c05d774(*(SDMEMBLK *)(st + 0x464), ST32(0x474), ST32(0x478));
end:
    SD2_IMASK_SET(im);
    if (cb_func == -1) {
        do {
            sdMemBlkGetStat(handle, (SDE_MEMBLK_STAT *)&DAT_8c12e4e4);
        } while (DAT_8c12e4e4 != 1);
    }
    if (err) sdSysErrTrap((void *)0x8C0611AC, err);
    return err;
}

/* 8C0614DA: sdMltDownloadExFinish: the status of the download's handle (state +0x480) is set to 1 and its user set's
   callback run; the state's handle is then cleared. Always 0. The interrupt mask is set while it runs. */
SDE_ERR sdMltDownloadExFinish(void)
{
    Uint32 im;

    SD2_IMASK_MAX(im);
    sdMemBlkSetStat(*(SDMEMBLK *)((Uint8 *)sd_state + 0x480), 1);
    sdMemBlkExecuteUserSetCallback(*(SDMEMBLK *)((Uint8 *)sd_state + 0x480));
    *(SDMEMBLK *)((Uint8 *)sd_state + 0x480) = 0;
    SD2_IMASK_SET(im);
    return 0;
}
