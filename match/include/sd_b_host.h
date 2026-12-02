/* sd_b_host.h: the sound library's host command queue and its buffers (Sega's sg_sd2): the ring of commands the
   drivers' set routines queue (FUN_8c05eb6c, the ring at sd_state +0x10), the second buffer that moves them to the
   primary buffer (sdHostCmd2nd*), the primary buffer the memory transfer sends (sdHostCmdPrim*), and the server that
   sends the second buffer. The state is sd_state (8C12E430, sd_memblk.h); the fields past its first 0x58 bytes are read
   by offset (SD_B_U32, SD_B_PTR). */
#ifndef SD_B_HOST_H
#define SD_B_HOST_H

#include "sdk.h"
#include "sd_memblk.h"

/* a host command: a 32-bit command word, then 16 bytes of its arguments (arg[0] is at +4). The set routines build
   one of these in sd_b_cmd_buf (sd_b_drv.h) and queue it. */
typedef struct SdHostCmd {
    Uint32 id;              /* +0: the command (7 MIDI speed, 0x26 PSTM pan, ...) */
    Uint8 arg[16];          /* +4: its arguments */
} SdHostCmd;

/* an entry of the ring: 0x20 bytes. valid is 1 once queued and 0 once the primary buffer took it; the command is
   copied to cmd (+8, 20 bytes); timer is the timer's count when it was queued. */
typedef struct SdHostEntry {
    Uint32 valid;           /* +0 */
    Uint32 timer;           /* +4 */
    SdHostCmd cmd;          /* +8 */
    Uint8 unk_1C[4];        /* +0x1C: not used */
} SdHostEntry;

/* the ring (sd_state +0x10): the entries, their count, the number of commands queued and not yet sent, the index
   the next command goes in, the index the next one is sent from, and the busy flag of the send */
typedef struct SdHostRing {
    Uint8 *base;            /* +0x10: the entries (0x20 bytes each) */
    Uint32 cap;             /* +0x14: how many */
    Sint32 pending;         /* +0x18: queued, not sent (up to 0x200) */
    Uint32 widx;            /* +0x1C */
    Uint32 ridx;            /* +0x20 */
    Sint32 busy;            /* +0x24: 1 while a send is in progress */
} SdHostRing;

#define SD_B_U32(off)  (*(Uint32 *)((Uint8 *)sd_state + (off)))
#define SD_B_PTR(off)  (*(void **)((Uint8 *)sd_state + (off)))
#define SD_B_RING      ((SdHostRing *)((Uint8 *)sd_state + 0x10))

/* the state's running flag (sd2_sys.h names it the same) and the library's globals of this file */
extern Sint32 DAT_8c12e42c;             /* 8C12E42C: 1 while the library runs */
extern Uint8 *sd_b_host_2nd_buf;        /* 8C12E438: the second buffer (sdHostCmd2ndBufInit) */
extern Uint8 *sd_b_host_prim_buf;       /* 8C12E43C: the primary buffer (sdHostCmdPrimBufInit) */
extern Uint8 sdgHostCmd2ndDefault[32];  /* 8C0DA7A0: the entry a second buffer's entries start as */

/* the library's routines and callees of other files (declared where their own C is not included) */
Sint32 FUN_8c05eb6c(SdHostCmd *cmd);                 /* 8C05EB6C: queues one command */
void FUN_8c0641c0(void *obj, Uint8 *flag);           /* 8C0641C0: sets *flag to whether the send must wait */
void FUN_8c0642ac(void *obj, Sint32 v);              /* 8C0642AC */
Sint32 FUN_8c0618b8(void *ptr, Sint32 dst, Uint32 sz, void *cb, void *arg);   /* 8C0618B8: the CPU transfer */
Sint32 sdMemBlkTransfer(SdMemBlk *p, Sint32 dst);    /* 8C05FE60 */
Uint32 syTmrGetCount(void);                          /* 8C02A5A6 */
void sdSysErrTrap(void *routine, Sint32 err);        /* 8C064510 */

Sint32 sdHostCmd2ndBufInit(void *buf, Uint32 count);  /* 8C05E71C */
Sint32 sdHostCmd2ndBufSend(void);                     /* 8C05E7C8 */
Sint32 sdHostCmdPrimBufFlush(void);                   /* 8C05E8D8 */
void sdHostCmdPrimBufFlushCallback(void *arg);        /* 8C05E94C */
Sint32 sdHostCmdPrimBufInit(void *buf);               /* 8C05E9E0 */
Sint32 sdHostCmdPrimBufSet(SdHostEntry *e);           /* 8C05EA94 */
Sint32 sdHostCmdServer(void);                         /* 8C05EB10 */

#endif
