/* sd_c_memblk_xfer.c: the memory block transfers (Sega's sg_sd2): the library's start of its handles (sdMemBlkInit),
   the transfer (sdMemBlkTransfer) with its CPU and DMA paths (sdMemBlkCpuTransfer is the game's; sdMemBlkDmaTransfer
   here), the end of a transfer, the server, the transfer mode, and the destroy-all. The G2 DMA channel's routines are
   the game's (FUN_8c02xxxx, declared in sd_c_memblk_xfer.h). The DMA's source and destination addresses are AICA RAM
   (0xA0800000 on): they are only passed on, never read here. */
#include "sd_c_memblk_xfer.h"

Sint32 sd_dma_status;       /* 8C12E434: the result of the last DMA start (0 when it went) */
Sint32 sd_dma_fails;        /* 8C12E440: the DMA starts that failed */
Sint32 sd_dma_log_idx;      /* 8C12E444: the next DMA log record, wrapping at 0xFF */
void *sd_memblk_ref;        /* 8C12E448: the address of the handle table's pointer (state +0x4C) */

/* 8C05F21A: counts a DMA start that failed */
void sd_memblk_dma_fail(void)
{
    sd_dma_fails = sd_dma_fails + 1;
}

/* 8C05EFC0: destroys every handle in use (MBLK), except the three the library keeps (state +0x30, +0x438, +0x464);
   0xD000001 when the library is not started */
Sint32 sdMemBlkDestroyAll(void)
{
    Sint32 err = 0;
    Uint32 old;
    Sint32 i;
    SdMemBlk *b;

    SD_IMASK_MAX(old);
    if (sd_state == 0) {
        err = 0xD000001;
    } else {
        i = 0;
        for (;;) {
            b = (SdMemBlk *)((Uint8 *)SD_ST->memblk + i);
            if (b->magic == SD_MEMBLK_MAGIC && (void *)b != SD_ST->keep_464 &&
                (void *)b != SD_ST->keep_438 && (void *)b != SD_ST->keep_30) {
                FUN_8c05eeac(b);
            }
            i += 0x40;
            if ((Uint32)i >= 0x1000u) break;
        }
    }
    SD_IMASK_SET(old);
    if (err != 0) sdSysErrTrap(sdMemBlkDestroyAll, err);
    return err;
}

/* 8C05F620: the library's handles: n handles on the table tbl (set to 0xFF, then each a free handle with its index),
   and nlog DMA log records on log; the library's fields set, its G2 DMA soft interrupt set to 1, and the DMA channel
   taken. 0xD000001 when the library is not started, 0x7000203 for a null table */
Sint32 sdMemBlkInit(SdMemBlk *tbl, Sint32 n, void *log, Sint32 nlog)
{
    Sint32 err = 0;
    Uint32 old;
    Sint32 i;
    SdMemBlk *b;

    SD_IMASK_MAX(old);
    if (sd_state == 0) {
        err = 0xD000001;
    } else if (tbl == 0 || log == 0) {
        err = 0x7000203;
    } else {
        memset(tbl, 0xFF, (Uint32)n << 6);
        memset(log, 0xFF, (Uint32)nlog << 6);
        SD_ST->memblk = tbl;
        SD_ST->memblk_num = n;
        SD_ST->memblk_use = 0;
        SD_ST->dma_log = log;
        SD_ST->dma_log_num = nlog;
        SD_ST->transfer_num = 0;
        SD_ST->end_num = 0;
        SD_ST->cur = 0;
        sdSysG2DmaSetSoftInterrupt(1);
        sd_memblk_ref = &SD_ST->memblk;
        if (n > 0) {
            i = 0;
            for (;;) {
                b = (SdMemBlk *)((Uint8 *)SD_ST->memblk + (i << 6));
                b->magic = SD_MEMBLK_FREED;
                MB_W32(b, 0x04, i);
                b->stat = 0;
                MB_W32(b, 0x2C, 0xFFFFFFFF);
                MB_W32(b, 0x30, 0);
                i++;
                if (i >= n) break;
            }
        }
        FUN_8c02aad4(&SD_ST->dma_ch, 0);
    }
    SD_IMASK_SET(old);
    if (err != 0) sdSysErrTrap(sdMemBlkInit, err);
    return err;
}

/* 8C05FCC0: the transfer mode (0 CPU, 1 DMA) into the library's state; waits while a handle is being transferred
   (sdSysServer serves the driver meanwhile). 0xD000001 when the library is not started */
Sint32 sdMemBlkSetTransferMode(Sint32 mode)
{
    Sint32 err = 0;
    Uint32 old;

    SD_IMASK_MAX(old);
    if (sd_state == 0) {
        err = 0xD000001;
    } else {
        while (SD_ST->cur != 0) {
            sdSysServer();
        }
        SD_ST->mode = mode;
    }
    SD_IMASK_SET(old);
    if (err != 0) sdSysErrTrap(sdMemBlkSetTransferMode, err);
    return err;
}

/* 8C05FA68: when it is called with the interrupts all masked, and the DMA's soft interrupt is 1, a handle is being
   transferred and the DMA channel is not busy, the channel is served (FUN_8c02a9f8). Always returns 0 */
Sint32 sdMemBlkServer(void)
{
    Uint32 old;
    Sint32 busy[2];

    SD_IMASK_MAX(old);
    if (old == 15) {
        FUN_8c02aa84(SD_ST->dma_ch, busy);
        if (SD_ST->soft_int == 1 && busy[0] != 1 && SD_ST->cur != 0) {
            FUN_8c02a9f8(SD_ST->dma_ch);
        }
    }
    SD_IMASK_SET(old);
    return 0;
}

/* 8C05F084: starts the DMA of handle p's buffer (its size a multiple of 32 bytes; 0x3000002 when not) to AICA RAM at
   0xA0800000 + off: the channel set up, the start time into p, the handle becomes the one being transferred, and a log
   record written. The handle check's error is returned first */
Sint32 sdMemBlkDmaTransfer(SdMemBlk *p, Uint32 off)
{
    Sint32 err;
    Uint32 old;
    Uint32 u;
    Uint8 *rec;

    SD_IMASK_MAX(old);
    err = sdMemBlkCheck(p);
    if (err == 0) {
        if ((p->real_sz & 0x1F) == 0) {
            sd_dma_status = 0;
            sd_dma_status = FUN_8c02ad48(SD_ST->dma_ch, 0xA0800000u + off, (Uint32)p->real_ptr, p->real_sz,
                                         0, 1, 1, (void *)sdMemBlkEndTransferHandller, p);
            if (sd_dma_status != 0) sd_memblk_dma_fail();
            MB_TIME(p) = syTmrCountToMicro(syTmrGetCount());
            sd_dma_status = FUN_8c02af68(SD_ST->dma_ch, 0);
            if (sd_dma_status != 0) sd_memblk_dma_fail();
            SD_ST->cur = p;
            SD_ST->transfer_num = SD_ST->transfer_num + 1;
            rec = (Uint8 *)SD_ST->dma_log + sd_dma_log_idx * 0x20;
            MB_W32(rec, 0x00, SD_ST->transfer_num);
            MB_W32(rec, 0x04, 0xA0800000u + off);
            MB_W32(rec, 0x08, (Uint32)p->real_ptr);
            MB_W32(rec, 0x0C, p->real_sz);
            MB_W32(rec, 0x10, MB_TIME(p));
            MB_W32(rec, 0x14, sd_dma_status);
            /* the index goes on, wrapping: a negative index stays negative, its magnitude wrapping at 0xFF */
            u = (Uint32)sd_dma_log_idx + 1;
            if ((Sint32)u < 0) {
                sd_dma_log_idx = -(Sint32)((0u - u) & 0xFF);
            } else {
                sd_dma_log_idx = (Sint32)(u & 0xFF);
            }
        } else {
            err = 0x3000002;
        }
    }
    if (err != 0) sdSysErrTrap(sdMemBlkDmaTransfer, err);
    SD_IMASK_SET(old);
    return err;
}

/* 8C05ED50 is the CPU transfer (the game's). 8C05F234: the end of a transfer of handle p (its callback from the
   transfer): its time, its state 1, its real use's callback run (sd_memblk_exec_real_trap), the transfer ended, and the
   next queued handle started by the transfer mode. The game's routine also returns the interrupt mask it restored,
   as the value of its SR; nothing here reads it, so this routine returns nothing */
void sdMemBlkEndTransferHandller(SdMemBlk *p)
{
    Uint32 old;
    Sint32 n;
    void *h;
    Uint32 arg;

    SD_IMASK_MAX(old);
    if (p->stat != 1) {
        MB_W32(p, 0x30, syTmrCountToMicro(syTmrGetCount()));
        p->stat = 1;
        sd_memblk_exec_real_trap(p);
        SD_ST->cur = 0;
        SD_ST->end_num = SD_ST->end_num + 1;
        sdMemBlkQueueGetPushNum(&n);
        if (n > 0) {
            sdMemBlkQueuePop(&h, (void **)&arg);
            if (SD_ST->mode == 0) {
                sdMemBlkCpuTransfer(h, arg);
            } else if (SD_ST->mode == 1) {
                sdMemBlkDmaTransfer(h, arg);
            }
        }
    }
    SD_IMASK_SET(old);
}

/* 8C05FE60: transfers handle p (from src): the soft interrupt kept and set to 0 while it runs; the handle must be
   free (state not 2, 0x6000001 when busy) and is set busy (2), then transferred by the mode: CPU (sdMemBlkCpuTransfer),
   or DMA through the queue (pushed, popped, sdMemBlkDmaTransfer; when its callback is -1 the DMA is waited for).
   The soft interrupt put back at the end */
Sint32 sdMemBlkTransfer(SdMemBlk *p, Uint32 src)
{
    Sint32 err;
    Uint32 old;
    Sint32 sv;              /* the saved mask, or -1 once the DMA path has put it back */
    Uint32 soft = 0;
    Sint32 stat = 0;
    Sint32 busy = 0;
    void *a, *b;

    SD_IMASK_MAX(old);
    sv = (Sint32)old;
    sdSysG2DmaGetSoftInterrupt(&soft);
    sdSysG2DmaSetSoftInterrupt(0);
    err = sdMemBlkCheck(p);
    if (err == 0) {
        sdMemBlkGetStat(p, &stat);
        if (stat == 2) {
            err = 0x6000001;
        } else {
            sd_dma_status = 0;
            err = sdMemBlkSetStat(p, 2);
            if (err == 0) {
                if (SD_ST->mode == 0) {
                    err = sdMemBlkCpuTransfer(p, src);
                    if (err != 0) goto finish;
                } else if (SD_ST->mode == 1) {
                    err = sdMemBlkQueuePush(p, src);
                    if (err == 0 && SD_ST->cur == 0) {
                        sdMemBlkQueuePop(&a, &b);
                        err = sdMemBlkDmaTransfer((SdMemBlk *)a, (Uint32)b);
                        if (err == 0 && p->real_cb == (void *)-1) {
                            sdSysG2DmaSetSoftInterrupt(1);
                            do {
                                FUN_8c02aa84(SD_ST->dma_ch, &busy);
                                sdSysServer();
                            } while (busy == 1);
                            sdSysG2DmaSetSoftInterrupt(soft);
                            SD_IMASK_SET(old);
                            sv = -1;
                        }
                    }
                }
            }
        }
    }
finish:
    sdSysG2DmaSetSoftInterrupt(soft);
    if (sv >= 0) SD_IMASK_SET(old);
    if (err != 0) sdSysErrTrap(sdMemBlkTransfer, err);
    return err;
}
