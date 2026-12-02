/* sd_g_pstm.h: the sound library's PCM stream ports (Sega's sg_sd2, the sdPstm* routines, match/src/sd_g_*.c, tests in
   match/tests/sd_g_*.py): a stream's record in the library's port table (sd_state +4: sixteen records of 0x2A0 bytes), the
   stream's work block (sd_state +0, 0x70 bytes a port, the index in its first byte), the two host commands the stream
   routines queue, and the sound-library routines of the other files these call. The state is sd_state (sd_state.h). */
#ifndef SD_G_PSTM_H
#define SD_G_PSTM_H

#include "sd_memblk.h"          /* sdk.h, sd_state.h, the memory block routines */

/* a slot's 32 bytes of parameters in the record (four slots, at +0xC, +0x8C, +0x10C and +0x18C) */
typedef struct SdPstmSlotPrm {
    Sint32 p00;                 /* +0: a byte is sent (the command's byte 2, as twice the value) */
    Sint32 p04;                 /* +4: sent as byte 3 */
    Sint32 p08;                 /* +8: sent as byte 6 */
    Uint8 unk_0C[4];
    Sint32 p10;                 /* +0x10: sent as byte 7 */
    Sint32 p14;                 /* +0x14: sent as byte 8 */
    Uint8 unk_18[8];
} SdPstmSlotPrm;

/* a PCM stream's record: 0x2A0 bytes, from the port table (sd_state +4) at the stream's index (the first byte of its
   handle) times 0x2A0. The fields the stream routines read and write, by offset as the game's routines do. */
typedef struct SdPstmPort {
    Uint32 magic;               /* +0x000: 'PSTM' */
    Sint32 index;               /* +0x004: the stream's number */
    Sint8 open;                 /* +0x008: the slots open (sdPstmClose takes them back) */
    Sint8 num;                  /* +0x009: the slots of the stream, 4 at most */
    Uint8 unk_0A[2];
    SdPstmSlotPrm prm_a[4];     /* +0x00C */
    SdPstmSlotPrm prm_b[4];     /* +0x08C: the default parameters (sd_pstm_prm_def) per slot */
    SdPstmSlotPrm prm_c[4];     /* +0x10C: the same */
    SdPstmSlotPrm prm_d[4];     /* +0x18C: the same */
    Sint16 pitch[4];            /* +0x20C: each slot's 16-bit pitch (sent as two bytes; -1 when none) */
    Uint8 unk_214[4];           /* +0x214: each slot's byte, sent with the pitch (0x80 when there is none) */
    Uint8 bank[4];              /* +0x218: each slot's sound memory bank number */
    Uint8 slot[4];              /* +0x21C: each slot's driver slot number (0xFF when none) */
    Sint32 mode;                /* +0x220: the stream's mode (sdPstmPlay's second argument: 0, 1 or 2) */
    Uint32 hz;                  /* +0x224: the stream's frequency (sdPstmPlay's third argument, 16 bits) */
    Sint32 st228[4];            /* +0x228: each slot's flag: 0 once its play command is queued */
    Sint32 pos238[4];           /* +0x238: each slot's offset (sdPstmIsTransferWaveData takes it off) */
    Uint8 unk_248[0x10];
    Sint32 play_mode;           /* +0x258: sdPstmPlay's mode, kept for a play the server makes */
    Sint32 play_hz;             /* +0x25C: sdPstmPlay's frequency, kept the same way */
    Sint32 play_req;            /* +0x260: 1 while a play is asked for (the server makes it, then clears this) */
    Sint32 onmem;               /* +0x264: 1 while the stream plays from the sound memory's on-memory data */
    Sint32 chunk;               /* +0x268: the size of one transfer of the on-memory data */
    Sint32 flag26c;             /* +0x26C: 1: the server clears the positions instead of stopping at the end */
    Uint8 unk_270[0x10];
    Sint32 pos[4];              /* +0x280: each slot's position in the on-memory data */
    SdMemBlk *handle[4];        /* +0x290: each slot's memory block handle (the on-memory data's) */
} SdPstmPort;

/* the library's state beyond SdState's first part, read by offset: the stream work block pointer (+0), the port table
   (+4), the sound memory base (+0x94), the slot count and open count (+0x35 and +0x38) and the slot table (+0x3A) */
#define SD_G_PTR(off)   (*(Uint8 **)((Uint8 *)sd_state + (off)))
#define SD_G_U8(off)    (*(Uint8 *)((Uint8 *)sd_state + (off)))
#define SD_G_U32(off)   (*(Uint32 *)((Uint8 *)sd_state + (off)))
/* the record of the stream whose handle (its work block's first byte: the index) is h */
#define SD_G_PORT(h)    (&((SdPstmPort *)SD_G_PTR(4))[(Sint32)*(Sint8 *)(h)])

/* a host command of a stream routine: the word, then 16 bytes of arguments (arg[0] at +4) */
typedef struct {
    Uint32 id;
    Uint8 arg[16];
} SdPstmCmd;

/* the host commands the stream routines build, at 8C12E4E8 (sdPstmPlay: 0x21 and its bytes) and 8C12E4FC (sdPstmResetPrm:
   0x2E and the slot), and the state's stream tables the module init clears (8C122324 the work blocks, 8C124A84 the records) */
extern SdPstmCmd sd_pstm_cmd_play;
extern SdPstmCmd sd_pstm_cmd_reset;
extern Uint8 sd_handles[];
extern Uint8 sd_port_recs[];
extern Uint8 sd_pstm_prm_def[32];   /* 8C0DA7E8: the default parameters of a stream's slot */
extern Sint32 sd_dma_status;        /* 8C12E434: the result of the last DMA start */

/* the sound library's routines of other files that these call (their addresses in the comments) */
Sint32 FUN_8c05eb6c(void *cmd);     /* 8C05EB6C: queues one host command */
Sint32 sdPstmStop(Sint8 *h);        /* 8C062B10 */
Sint32 sdPstmTransferWaveData(Sint8 *h, Sint32 slot, SdMemBlk *hb);   /* 8C062C70 */
Sint32 sdModuleClose(Sint8 *h);     /* 8C06158C */
Sint32 sdMemBlkGetUserSetSz(SdMemBlk *p, Uint32 *sz);       /* 8C05F5A8 */
Sint32 sdMemBlkGetUserSetPtr(SdMemBlk *p, void **ptr);      /* 8C05F530 */
Sint32 sdSndMemBlockGetMap(Sint32 bank_type, Sint8 bank_num, Sint32 *ptr, Sint32 *sz);   /* 8C063EE4 */
Uint32 FUN_8c06409c(Uint32 off, Sint32 *dst);               /* 8C06409C: reads a word of the sound memory */
Sint32 FUN_8c02b450(void *src, void *dst, Uint32 size, Uint32 count, Sint32 src_mode, Sint32 dst_mode);   /* memory to G2 */
Float sd_log10_checked(Float x);        /* 8C074E68: log10 of x (in fr4, the result in fr0) */

/* the routines of the sd_g_*.c files, in address order */
Sint32 sdModuleRefInit(void);                                                   /* 8C0616F0 */
Sint32 FUN_8c0618b8(Uint32 src, Sint32 off, Sint32 size, void (*cb)(void *), void *arg);   /* 8C0618B8 */
Sint32 sdPstmClose(Sint8 *h);                                                   /* 8C061958 */
Sint32 sdPstmCloseAll(void);                                                    /* 8C061A54 */
Sint32 sdPstmGetCurAdr(Sint8 *h, Sint32 slot, Sint32 *cur);                     /* 8C061B0C */
Sint32 sdPstmIsTransferWaveData(Sint8 *h, Sint32 slot, Sint32 len, Uint32 *ok); /* 8C061C20 */
Sint32 sdPstmOnMemServer(Sint8 *h);                                             /* 8C061D5C */
Sint32 sdPstmOnMemStop(Sint8 *h);                                               /* 8C061F2C */
Sint32 sdPstmPlay(Sint8 *h, Sint32 mode, Uint16 hz);                            /* 8C061FA4 */
Sint32 sdPstmCalcHzToBaseNote(Uint8 *base, Sint8 *fine, Float hz);              /* 8C0621A0 */
Sint32 sdPstmResetPrm(Sint8 *h, Sint8 slot);                                    /* 8C062210 */
Sint32 sdPstmResetPrmWrk(Sint8 *h, Sint32 slot);                                /* 8C0622E4 */

#endif
