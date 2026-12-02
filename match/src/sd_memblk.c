/* sd_memblk.c: the sound library's memory blocks (Sega's sg_sd2): the handles that create them, the checks on
   a handle, and the fields the library sets on one (its state, the user's set, the real use). Each set routine
   returns the handle check's error, and reports a failure through sdSysErrTrap. The interrupt mask is raised
   while the library's table is changed (set_imask), as Sega's code does. */
#include "sd_memblk.h"

SdState *sd_state;      /* 8C12E430 */

/* 8C05ECE0: the error for a handle: 0 when it is a block (in use or being freed), 0xD000001 when the library is not
   started, 0x7000103 for a null or -1 handle, 0x7000102 for memory that is not a handle */
Sint32 sdMemBlkCheck(SdMemBlk *p)
{
    Sint32 err;

    if ((Uint32)sd_state == 0 || (Uint32)sd_state == 0xFFFFFFFFu) {
        err = 0xD000001;
    } else if (p == 0 || (Uint32)p == 0xFFFFFFFFu) {
        err = 0x7000103;
    } else if (p->magic == SD_MEMBLK_MAGIC || p->magic == SD_MEMBLK_FREED) {
        err = 0;
    } else {
        err = 0x7000102;
    }
    if (err != 0) sdSysErrTrap(sdMemBlkCheck, err);
    return err;
}

/* 8C05EDE8: takes a free handle (the first whose magic is not in use) into *handle: its state 0 and default parameters
   (sdMemBlkSetStat, sdMemBlkSetPrm with all zero), and counts it. *handle is 0 when all 64 are in use */
Sint32 sdMemBlkCreate(SdMemBlk **handle)
{
    SdMemBlk *b;
    Sint32 err = 0;
    Sint32 i;
    Uint32 old;

    old = get_imask();
    set_imask(15);
    b = sd_state->memblk;
    if (sd_state == 0) {
        err = 0xD000001;
    } else {
        for (i = 0; i != SD_MEMBLK_HANDLE_NUM; i++) {
            if (b->magic != SD_MEMBLK_MAGIC) {
                b->magic = SD_MEMBLK_MAGIC;
                *handle = b;
                sdMemBlkSetStat(b, 0);
                sdMemBlkSetPrm(*handle, 0, 0, 0, 0);
                sd_state->memblk_use++;
                goto done;
            }
            b++;
        }
        err = 0x7000101;
        *handle = 0;
    }
done:
    set_imask(old);
    if (err != 0) sdSysErrTrap(sdMemBlkCreate, err);
    return err;
}

/* 8C05F430: the handle's state into *stat (an error 0x7000203 when stat is null) */
Sint32 sdMemBlkGetStat(SdMemBlk *p, Sint32 *stat)
{
    Sint32 err;
    Uint32 old;

    old = get_imask();
    set_imask(15);
    err = sdMemBlkCheck(p);
    if (err == 0) {
        if (stat == 0) {
            err = 0x7000203;
        } else {
            *stat = p->stat;
        }
    }
    set_imask(old);
    if (err != 0) sdSysErrTrap(sdMemBlkGetStat, err);
    return err;
}

/* 8C05FC98: sets the handle's state; returns the handle check's error */
Sint32 sdMemBlkSetStat(SdMemBlk *p, Sint32 stat)
{
    Sint32 err = sdMemBlkCheck(p);
    if (err == 0) p->stat = stat;
    return err;
}

/* 8C05FBB8: the real use of the handle: its buffer, size and callback (the state set to 0 after); returns 0x6000001
   and sets nothing when the handle is busy (state 2) */
Sint32 sdMemBlkSetRealUseAll(SdMemBlk *p, void *ptr, Uint32 sz, void *cb, void *arg)
{
    Sint32 err = sdMemBlkCheck(p);
    Sint32 stat;

    if (err == 0) {
        sdMemBlkGetStat(p, &stat);
        if (stat == 2) {
            err = 0x6000001;
        } else {
            sdMemBlkSetRealUsePtr(p, ptr);
            sdMemBlkSetRealUseSz(p, sz);
            sdMemBlkSetRealUseCallback(p, cb, arg);
            sdMemBlkSetStat(p, 0);
        }
    }
    if (err != 0) sdSysErrTrap(sdMemBlkSetRealUseAll, err);
    return err;
}

/* 8C05FD80: the same for the user's set (its buffer, size and callback, the state then 0) */
Sint32 sdMemBlkSetUserSetAll(SdMemBlk *p, void *ptr, Uint32 sz, void *cb, void *arg)
{
    Sint32 err = sdMemBlkCheck(p);
    Sint32 stat;

    if (err == 0) {
        sdMemBlkGetStat(p, &stat);
        if (stat == 2) {
            err = 0x6000001;
        } else {
            sdMemBlkSetUserSetPtr(p, ptr);
            sdMemBlkSetUserSetSz(p, sz);
            sdMemBlkSetUserSetCallback(p, cb, arg);
            sdMemBlkSetStat(p, 0);
        }
    }
    if (err != 0) sdSysErrTrap(sdMemBlkSetUserSetAll, err);
    return err;
}

/* 8C05FAE8: the handle's parameters, the real use and the user's set alike; the first failure stops it */
Sint32 sdMemBlkSetPrm(SdMemBlk *p, void *ptr, Uint32 sz, void *cb, void *arg)
{
    Sint32 err;
    Uint32 old;

    old = get_imask();
    set_imask(15);
    err = sdMemBlkCheck(p);
    if (err == 0) {
        err = sdMemBlkSetRealUseAll(p, ptr, sz, cb, arg);
        if (err == 0) err = sdMemBlkSetUserSetAll(p, ptr, sz, cb, arg);
    }
    set_imask(old);
    if (err != 0) sdSysErrTrap(sdMemBlkSetPrm, err);
    return err;
}

/* 8C05FC48 to 8C05FE60 (the fields): each sets one of the handle's fields after the check, and returns the check's
   error (0 when it was set) */
Sint32 sdMemBlkSetRealUsePtr(SdMemBlk *p, void *ptr)
{
    Sint32 err = sdMemBlkCheck(p);
    if (err == 0) p->real_ptr = ptr;
    return err;
}

Sint32 sdMemBlkSetRealUseSz(SdMemBlk *p, Uint32 sz)
{
    Sint32 err = sdMemBlkCheck(p);
    if (err == 0) p->real_sz = sz;
    return err;
}

Sint32 sdMemBlkSetRealUseCallback(SdMemBlk *p, void *cb, void *arg)
{
    Sint32 err = sdMemBlkCheck(p);
    if (err == 0) {
        p->real_cb = cb;
        p->real_cb_arg = arg;
    }
    return err;
}

Sint32 sdMemBlkSetUserSetPtr(SdMemBlk *p, void *ptr)
{
    Sint32 err = sdMemBlkCheck(p);
    if (err == 0) p->user_ptr = ptr;
    return err;
}

Sint32 sdMemBlkSetUserSetSz(SdMemBlk *p, Uint32 sz)
{
    Sint32 err = sdMemBlkCheck(p);
    if (err == 0) p->user_sz = sz;
    return err;
}

Sint32 sdMemBlkSetUserSetCallback(SdMemBlk *p, void *cb, void *arg)
{
    Sint32 err = sdMemBlkCheck(p);
    if (err == 0) {
        p->user_cb = cb;
        p->user_cb_arg = arg;
    }
    return err;
}
