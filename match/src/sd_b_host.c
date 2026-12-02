/* sd_b_host.c: the sound library's host command queue (Sega's sg_sd2): the ring the drivers queue their commands on
   (FUN_8c05eb6c), the second buffer that moves them on (sdHostCmd2ndBufInit and sdHostCmd2ndBufSend), the primary
   buffer the transfer to the sound driver is made from (sdHostCmdPrimBuf*), and the server that sends the second
   buffer (sdHostCmdServer). The routines that change the ring run with interrupts masked (get_imask / set_imask). */
#include "sd_b_host.h"

extern void *memset();
extern void *memcpy();

Uint8 *sd_b_host_2nd_buf;       /* 8C12E438 */
Uint8 *sd_b_host_prim_buf;      /* 8C12E43C */

/* 8C05EB6C: queues one command (copied from cmd, 20 bytes) on the ring: the entry at the write index gets valid 1, the
   command and the timer's count; the write index moves on (back to 0 at the end), and the queued count goes up. 0xA000001
   when 0x200 are queued, 0xD000001 when the library is not started. */
Sint32 FUN_8c05eb6c(SdHostCmd *cmd)
{
    SdHostRing *r;
    SdHostEntry *e;
    Uint8 *src, *dst;
    Uint32 i, old;
    Sint32 k, err = 0;

    old = get_imask();
    set_imask(15);
    if (sd_state == 0) {
        err = 0xD000001;
    } else {
        r = SD_B_RING;
        if (r->pending == 0x200) {
            err = 0xA000001;
        } else {
            i = r->widx;
            r->widx = i + 1;
            e = (SdHostEntry *)(r->base + i * 0x20);
            e->valid = 1;
            src = (Uint8 *)cmd;
            dst = (Uint8 *)&e->cmd;
            for (k = 0; k < 20; k++) dst[k] = src[k];
            e->timer = syTmrGetCount();
            r->pending++;
            if (r->widx == r->cap) r->widx = 0;
        }
    }
    set_imask(old);
    if (err != 0) sdSysErrTrap(FUN_8c05eb6c, err);
    return err;
}

/* 8C05E71C: the second buffer: its entries (count of them, buf of 0x20 bytes each) are set up, each as
   sdgHostCmd2ndDefault; the ring's indices, queued count and busy flag are 0. 0xD000001 when the library is not started */
Sint32 sdHostCmd2ndBufInit(void *buf, Uint32 count)
{
    SdHostRing *r;
    Uint8 *e;
    Uint32 i, k;
    Sint32 err = 0;

    if (sd_state == 0) {
        err = 0xD000001;
    } else {
        r = SD_B_RING;
        r->base = (Uint8 *)buf;
        r->cap = count;
        r->pending = 0;
        r->widx = 0;
        r->ridx = 0;
        r->busy = 0;
        sd_b_host_2nd_buf = (Uint8 *)buf;
        memset(buf, 0, count << 5);
        for (i = 0; i < count; i++) {
            e = (Uint8 *)buf + i * 0x20;
            for (k = 0; k < 32; k++) e[k] = sdgHostCmd2ndDefault[k];
        }
    }
    if (err != 0) sdSysErrTrap(sdHostCmd2ndBufInit, err);
    return err;
}

/* 8C05E7C8: sends the second buffer: while it is not busy, the queued entries from the read index on go to the primary
   buffer (up to 0x20 of them, or the queued count) and the primary buffer is flushed. Busy (a send in progress, or the
   callback's flag says so) gives 0xB000003. 0xD000001 when the library is not started. */
Sint32 sdHostCmd2ndBufSend(void)
{
    SdHostRing *r;
    SdHostEntry *e;
    Uint8 busy = 0;
    Uint32 cap, i, ridx, old;
    Sint32 pending, sent = 0, err = 0;

    old = get_imask();
    set_imask(15);
    if (sd_state == 0) {
        err = 0xD000001;
    } else {
        r = SD_B_RING;
        cap = r->cap;
        pending = r->pending;
        if (cap != 0) {
            FUN_8c0641c0(SD_B_PTR(0x98), &busy);
            if (busy == 0 && r->busy != 1) {
                r->busy = 1;
                for (i = 0; i < cap; i++) {
                    ridx = r->ridx;
                    r->ridx = ridx + 1;
                    if (r->ridx == cap) r->ridx = 0;
                    e = (SdHostEntry *)(r->base + ridx * 0x20);
                    if (e->valid == 1) {
                        err = sdHostCmdPrimBufSet(e);
                        if (err != 0) goto done;
                        sent++;
                        if (sent == 0x20 || sent == pending) break;
                    }
                }
                err = sdHostCmdPrimBufFlush();
            } else {
                err = 0xB000003;
            }
        }
    }
done:
    set_imask(old);
    if (err != 0) sdSysErrTrap(sdHostCmd2ndBufSend, err);
    return err;
}

/* 8C05E8D8: flushes the primary buffer to the sound driver: its count (rounded up to even) of 16-byte entries goes
   through the memory block (the callback sdHostCmdPrimBufFlushCallback when done) and is transferred to the driver's
   address; the flush count goes up when it succeeds */
Sint32 sdHostCmdPrimBufFlush(void)
{
    Sint32 err = 0;

    if (SD_B_U32(0xC) != 0) {
        if (SD_B_U32(0xC) & 1) SD_B_U32(0xC) += 1;
        err = sdMemBlkSetPrm(SD_B_PTR(0x30), SD_B_PTR(8), SD_B_U32(0xC) << 4,
                             sdHostCmdPrimBufFlushCallback, (Uint8 *)sd_state + 8);
        if (err == 0) {
            err = sdMemBlkTransfer(SD_B_PTR(0x30), SD_B_U32(0xA0));
            if (err == 0) SD_B_U32(0x28) += 1;
        }
    }
    if (err != 0) sdSysErrTrap(sdHostCmdPrimBufFlush, err);
    return err;
}

/* 8C05E94C: the memory block's callback when a flush is done: the callback count goes up, the G2 side is told the
   transfer is over (FUN_8c0642ac), each entry's first byte of the primary buffer is cleared, and the primary buffer is
   empty (count 0, not busy). The argument is not used. (The game's return value is the status register the routine
   restores, which nothing reads.) */
void sdHostCmdPrimBufFlushCallback(void *arg)
{
    Uint8 *buf;
    Uint32 old;
    Sint32 i;

    old = get_imask();
    set_imask(15);
    SD_B_U32(0x2C) += 1;
    FUN_8c0642ac(SD_B_PTR(0x98), 1);
    buf = (Uint8 *)SD_B_PTR(8);
    for (i = 0; ; i++) {
        if (i >= (Sint32)SD_B_U32(0xC)) break;
        buf[i << 4] = 0;
    }
    SD_B_U32(0xC) = 0;
    SD_B_U32(0x24) = 0;
    set_imask(old);
}

/* 8C05E9E0: the primary buffer: its memory is set to 0xFF and each entry's first byte to 0, its count 0, and a memory
   block created for the flush (the handle at sd_state +0x30). 0xD000001 when the library is not started */
Sint32 sdHostCmdPrimBufInit(void *buf)
{
    Uint8 *p;
    Uint32 i, old;
    Sint32 err = 0;

    old = get_imask();
    set_imask(15);
    if (sd_state == 0) {
        err = 0xD000001;
        set_imask(old);
    } else {
        sd_b_host_prim_buf = (Uint8 *)buf;
        SD_B_PTR(8) = buf;
        SD_B_U32(0xC) = 0;
        memset(SD_B_PTR(8), 0xFF, 0x200);
        p = (Uint8 *)SD_B_PTR(8);
        for (i = 0; i < 0x200; i += 0x10) p[i] = 0;
        err = sdMemBlkCreate((SdMemBlk **)((Uint8 *)sd_state + 0x30));
        if (err == 0) {
            set_imask(old);
        } else {
            set_imask(old);
        }
    }
    if (err != 0) sdSysErrTrap(sdHostCmdPrimBufInit, err);
    return err;
}

/* 8C05EA94: moves one queued entry into the primary buffer: its command's first byte, then 14 bytes of the command, go
   into the next 16-byte entry (the count goes up); the queued count goes down and the entry is no longer valid. 0xA000001
   when the primary buffer has 32 entries */
Sint32 sdHostCmdPrimBufSet(SdHostEntry *e)
{
    Uint8 *dst;
    Sint32 n, err = 0;

    if ((Sint32)SD_B_U32(0xC) < 0x20) {
        n = (Sint32)SD_B_U32(0xC);
        SD_B_U32(0xC) = n + 1;
        dst = (Uint8 *)SD_B_PTR(8) + n * 16;
        *dst = (Uint8)e->cmd.id;
        memcpy(dst + 2, (Uint8 *)e + 12, 14);
        e->valid = 0;
        SD_B_U32(0x18) -= 1;
    } else {
        err = 0xA000001;
    }
    if (err != 0) sdSysErrTrap(sdHostCmdPrimBufSet, err);
    return err;
}

/* 8C05EB10: the server of the host command queue: while the library runs and commands are queued, the second buffer is
   sent. Returns 0. */
Sint32 sdHostCmdServer(void)
{
    Uint32 old;

    old = get_imask();
    set_imask(15);
    if (sd_state != 0 && DAT_8c12e42c == 1 && (Sint32)SD_B_U32(0x18) > 0) sdHostCmd2ndBufSend();
    set_imask(old);
    return 0;
}
