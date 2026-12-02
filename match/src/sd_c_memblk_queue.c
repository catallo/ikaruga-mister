/* sd_c_memblk_queue.c: the memory block queue (Sega's sg_sd2): the handles waiting for their transfer, a ring of
   8-byte entries (the handle, its argument) in the table the user gives sdMemBlkQueueInit. Each routine takes the
   interrupt mask (set_imask) while it changes the library's table, as the other memory block routines do. */
#include "sd_c_memblk_queue.h"

void *sd_queue_buf_ref;     /* 8C12E44C: the table QueueInit was given (kept for the library) */
Sint32 sd_queue_num_ref;    /* 8C12E450: its size */
void *sd_queue_ref;         /* 8C12E454: the address of the queue's table pointer (state +0x78) */

/* 8C05F7B8: the queue on the table buf of n entries: the entries set to 0xFF, then each to the 8 bytes at
   DAT_8c0da7c0; the counts and the library's references set. 0xD000001 when the library is not started */
Sint32 sdMemBlkQueueInit(void *buf, Sint32 n)
{
    Sint32 err = 0;
    Uint32 old;
    Sint32 i, k;
    Uint8 *e;

    SD_IMASK_MAX(old);
    if (sd_state == 0) {
        err = 0xD000001;
    } else {
        SD_ST->queue = buf;
        SD_ST->queue_num = n;
        SD_ST->queue_push = 0;
        SD_ST->queue_pop = 0;
        SD_ST->queue_count = 0;
        sd_queue_ref = &SD_ST->queue;
        sd_queue_buf_ref = buf;
        sd_queue_num_ref = n;
        memset(SD_ST->queue, 0xFF, (Uint32)n << 3);
        if (n > 0) {
            i = 0;
            for (;;) {
                e = (Uint8 *)SD_ST->queue + (i << 3);
                for (k = 0; k < 8; k++) e[k] = DAT_8c0da7c0[k];
                i++;
                if (i >= n) break;
            }
        }
    }
    SD_IMASK_SET(old);
    if (err != 0) sdSysErrTrap(sdMemBlkQueueInit, err);
    return err;
}

/* 8C05F778: the number of entries in the queue, into *n (0xD000001 when the library is not started) */
Sint32 sdMemBlkQueueGetPushNum(Sint32 *n)
{
    Sint32 err = 0;

    if (sd_state == 0) {
        err = 0xD000001;
    } else {
        *n = SD_ST->queue_count;
    }
    if (err != 0) sdSysErrTrap(sdMemBlkQueueGetPushNum, err);
    return err;
}

/* 8C05F8A8: takes the oldest entry off the queue: its handle into *blk, its argument into *arg (both cleared in the
   queue); the pop index moves on, wrapping at the queue's size, and the count goes down */
Sint32 sdMemBlkQueuePop(void **blk, void **arg)
{
    Sint32 err = 0;
    Uint32 old;
    SdQueueEntry *e;

    SD_IMASK_MAX(old);
    if (sd_state == 0) {
        err = 0xD000001;
    } else {
        e = (SdQueueEntry *)((Uint8 *)SD_ST->queue + (SD_ST->queue_pop << 3));
        *blk = e->blk;
        *arg = (void *)e->arg;
        e->blk = 0;
        e->arg = 0;
        SD_ST->queue_pop = SD_ST->queue_pop + 1;
        if (SD_ST->queue_pop == SD_ST->queue_num) SD_ST->queue_pop = 0;
        SD_ST->queue_count = SD_ST->queue_count - 1;
    }
    SD_IMASK_SET(old);
    if (err != 0) sdSysErrTrap(sdMemBlkQueuePop, err);
    return err;
}

/* 8C05F990: puts a handle and its argument on the queue, if it is not full (0x6000101 when it is); the handle is
   checked first (sdMemBlkCheck) */
Sint32 sdMemBlkQueuePush(SdMemBlk *p, Uint32 arg)
{
    Sint32 err;
    Uint32 old;
    SdQueueEntry *e;

    SD_IMASK_MAX(old);
    err = sdMemBlkCheck(p);
    if (err == 0) {
        if (SD_ST->queue_count < SD_ST->queue_num) {
            e = (SdQueueEntry *)((Uint8 *)SD_ST->queue + (SD_ST->queue_push << 3));
            e->blk = p;
            e->arg = arg;
            SD_ST->queue_push = SD_ST->queue_push + 1;
            if (SD_ST->queue_push == SD_ST->queue_num) SD_ST->queue_push = 0;
            SD_ST->queue_count = SD_ST->queue_count + 1;
        } else {
            err = 0x6000101;
        }
    }
    SD_IMASK_SET(old);
    if (err != 0) sdSysErrTrap(sdMemBlkQueuePush, err);
    return err;
}
