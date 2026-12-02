/* sd_c_state.h: the sound library's state (sd_state, 8C12E430) as the memory-block transfer and queue routines read it:
   every field they use, by its offset (sd_memblk.h's SdState has the first ones), and the library's globals they set
   (8C12E434 to 8C12E454). */
#ifndef SD_C_STATE_H
#define SD_C_STATE_H

#include "sd_memblk.h"

typedef struct SdStateFull {
    Uint8 unk_00[0x30];
    void *keep_30;          /* +0x30: a handle the destroy-all routine leaves alone */
    Uint8 unk_34[0x4C - 0x34];
    SdMemBlk *memblk;       /* +0x4C: the 64 handles */
    Sint32 memblk_num;      /* +0x50: the handles' count (sdMemBlkInit's n) */
    Sint32 memblk_use;      /* +0x54: the handles in use */
    void *dma_log;          /* +0x58: the DMA log: 0x20-byte records (sdMemBlkInit's second table) */
    Sint32 dma_log_num;     /* +0x5C: its count */
    Sint32 transfer_num;    /* +0x60: transfers started (the number a log record carries) */
    Sint32 end_num;         /* +0x64: transfers ended (sdMemBlkEndTransferHandller) */
    void *dma_ch;           /* +0x68: the DMA channel (set by FUN_8c02aad4) */
    SdMemBlk *cur;          /* +0x6C: the handle being transferred now, 0 when none */
    Uint32 soft_int;        /* +0x70: the G2 DMA soft interrupt value (sdSysG2DmaSetSoftInterrupt) */
    Sint32 mode;            /* +0x74: the transfer mode: 0 CPU, 1 DMA (sdMemBlkSetTransferMode) */
    void *queue;            /* +0x78: the queue: its entries (SdQueueEntry) */
    Sint32 queue_num;       /* +0x7C: its size */
    Sint32 queue_push;      /* +0x80: the next entry to push */
    Sint32 queue_pop;       /* +0x84: the next entry to pop */
    Sint32 queue_count;     /* +0x88: the entries in use */
    Uint8 unk_8C[0x438 - 0x8C];
    void *keep_438;         /* +0x438: a handle the destroy-all routine leaves alone */
    Uint8 unk_43C[0x464 - 0x43C];
    void *keep_464;         /* +0x464: another such handle */
} SdStateFull;

/* one entry of the memory block queue: the handle waiting, and its argument (the source offset) */
typedef struct SdQueueEntry {
    SdMemBlk *blk;
    Uint32 arg;
} SdQueueEntry;

/* the interrupt mask, as the library sets it (the same macros as sd2_sys.h): SD_IMASK_MAX saves IMASK into im and
   sets it to 15; SD_IMASK_SET puts im back. The game's compiler does it with STC/LDC on SR; the host build has no SR. */
#ifdef __MWERKS__
#define SD_IMASK_MAX(im)   { register Uint32 sr_ = 0; asm { STC SR, sr_ }; (im) = (sr_ >> 4) & 0x0F; \
                             sr_ = (sr_ & 0xFFFFFF0F) | (0x0F << 4); asm { LDC sr_, SR }; }
#define SD_IMASK_SET(im)   { register Uint32 sr_ = 0; asm { STC SR, sr_ }; \
                             sr_ = (sr_ & 0xFFFFFF0F) | (((im) & 0x0F) << 4); asm { LDC sr_, SR }; }
#else
#define SD_IMASK_MAX(im)   ((im) = 0)
#define SD_IMASK_SET(im)   ((void)(im))
#endif

#define SD_ST ((SdStateFull *)sd_state)

extern void *memset(void *dst, Sint32 c, Uint32 n);     /* 8C075020: the SDK's memset */

/* the words at an offset in a block or a record: the time (+0x2C) of a handle is written as a 32-bit word */
#define MB_W32(p, off, v)  (*(Uint32 *)((Uint8 *)(p) + (off)) = (Uint32)(v))
#define MB_TIME(p)         (*(Uint32 *)((Uint8 *)(p) + 0x2C))

/* the library's globals these routines use (8C12E434 to 8C12E454; the one defined in each file is noted there) */
extern Sint32 sd_dma_status;        /* 8C12E434: the result of the last DMA start (sd_c_memblk_xfer.c) */
extern Sint32 sd_dma_fails;         /* 8C12E440: the DMA starts that failed (sd_c_memblk_xfer.c) */
extern Sint32 sd_dma_log_idx;       /* 8C12E444: the next DMA log record (sd_c_memblk_xfer.c) */
extern void *sd_memblk_ref;         /* 8C12E448: the address of the handle table's pointer, +0x4C (sd_c_memblk_xfer.c) */
extern void *sd_queue_buf_ref;      /* 8C12E44C: the queue's table, as QueueInit was given it (sd_c_memblk_queue.c) */
extern Sint32 sd_queue_num_ref;     /* 8C12E450: the queue's size, as QueueInit was given it (sd_c_memblk_queue.c) */
extern void *sd_queue_ref;          /* 8C12E454: the address of the queue's table pointer, +0x78 (sd_c_memblk_queue.c) */

/* the 8 bytes the queue's entries are set to at the start (the game's data at 8C0DA7C0, zero in the image) */
extern Uint8 DAT_8c0da7c0[8];

#endif
