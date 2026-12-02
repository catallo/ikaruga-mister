/* sd_c_memblk_cb.c: the memory block handles' fields and callbacks (Sega's sg_sd2): the getters of the real use's size
   and the user set's callback, buffer and size, and the routines that run a handle's callbacks. The getters take
   the interrupt mask (set_imask) as the other handle routines do; the callbacks do not. */
#include "sd_c_memblk_cb.h"

/* 8C05F3B8: the real use's size into *sz (0x7000203 when sz is null) */
Sint32 sdMemBlkGetRealUseSz(SdMemBlk *p, Uint32 *sz)
{
    Sint32 err;
    Uint32 old;

    SD_IMASK_MAX(old);
    err = sdMemBlkCheck(p);
    if (err == 0) {
        if (sz == 0) {
            err = 0x7000203;
        } else {
            *sz = p->real_sz;
        }
    }
    SD_IMASK_SET(old);
    if (err != 0) sdSysErrTrap(sdMemBlkGetRealUseSz, err);
    return err;
}

/* 8C05F4A8: the user set's callback and its argument into *cb and *arg (0x7000203 when either is null) */
Sint32 sdMemBlkGetUserSetCallback(SdMemBlk *p, void **cb, void **arg)
{
    Sint32 err;
    Uint32 old;

    SD_IMASK_MAX(old);
    err = sdMemBlkCheck(p);
    if (err == 0) {
        if (cb == 0 || arg == 0) {
            err = 0x7000203;
        } else {
            *cb = p->user_cb;
            *arg = p->user_cb_arg;
        }
    }
    SD_IMASK_SET(old);
    if (err != 0) sdSysErrTrap(sdMemBlkGetUserSetCallback, err);
    return err;
}

/* 8C05F530: the user set's buffer into *ptr (0x7000203 when ptr is null) */
Sint32 sdMemBlkGetUserSetPtr(SdMemBlk *p, void **ptr)
{
    Sint32 err;
    Uint32 old;

    SD_IMASK_MAX(old);
    err = sdMemBlkCheck(p);
    if (err == 0) {
        if (ptr == 0) {
            err = 0x7000203;
        } else {
            *ptr = p->user_ptr;
        }
    }
    SD_IMASK_SET(old);
    if (err != 0) sdSysErrTrap(sdMemBlkGetUserSetPtr, err);
    return err;
}

/* 8C05F5A8: the user set's size into *sz (0x7000203 when sz is null) */
Sint32 sdMemBlkGetUserSetSz(SdMemBlk *p, Uint32 *sz)
{
    Sint32 err;
    Uint32 old;

    SD_IMASK_MAX(old);
    err = sdMemBlkCheck(p);
    if (err == 0) {
        if (sz == 0) {
            err = 0x7000203;
        } else {
            *sz = p->user_sz;
        }
    }
    SD_IMASK_SET(old);
    if (err != 0) sdSysErrTrap(sdMemBlkGetUserSetSz, err);
    return err;
}

/* 8C05F328: runs the real use's callback with its argument, when the handle has one (not 0 and not -1); returns the
   handle check's error */
Sint32 sdMemBlkExecuteRealUseCallback(SdMemBlk *p)
{
    Sint32 err = sdMemBlkCheck(p);

    if (err == 0 && p->real_cb != 0 && p->real_cb != (void *)-1) {
        ((void (*)(void *))p->real_cb)(p->real_cb_arg);
    }
    if (err != 0) sdSysErrTrap(sdMemBlkExecuteRealUseCallback, err);
    return err;
}

/* 8C05F370: the same for the user set's callback */
Sint32 sdMemBlkExecuteUserSetCallback(SdMemBlk *p)
{
    Sint32 err = sdMemBlkCheck(p);

    if (err == 0 && p->user_cb != 0 && p->user_cb != (void *)-1) {
        ((void (*)(void *))p->user_cb)(p->user_cb_arg);
    }
    if (err != 0) sdSysErrTrap(sdMemBlkExecuteUserSetCallback, err);
    return err;
}

/* 8C05F2FC (no name in the game): the real use's callback run, its error trapped under this routine's own address */
Sint32 sd_memblk_exec_real_trap(SdMemBlk *p)
{
    Sint32 err = sdMemBlkExecuteRealUseCallback(p);

    if (err != 0) sdSysErrTrap(sd_memblk_exec_real_trap, err);
    return err;
}
