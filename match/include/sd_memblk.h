/* sd_memblk.h: the sound library's memory blocks (Sega's sg_sd2, the sdMemBlk* routines): the handles (SdMemBlk,
   0x40 bytes each, 64 of them in the library's state) that its memory transfers work on. The library's state
   (SdState, sd_state) is in sd_state.h, which this includes. */
#ifndef SD_MEMBLK_H
#define SD_MEMBLK_H

#include "sdk.h"
#include "sd_state.h"     /* SdState, sd_state (8C12E430) */

#define SD_MEMBLK_HANDLE_NUM  64
#define SD_MEMBLK_MAGIC       0x4B4C424Du    /* a handle in use: 'MBLK' */
#define SD_MEMBLK_FREED       0x6B6C626Du    /* a handle that was destroyed: 'mblk' */

typedef struct SdMemBlk {
    Uint32 magic;           /* +0x00: SD_MEMBLK_MAGIC or SD_MEMBLK_FREED; 0 or other when the handle is free */
    Uint8 unk_04[4];        /* +0x04: not set by these routines */
    Sint32 stat;            /* +0x08: the block's state (sdMemBlkSetStat): 2 means it is busy, the others are the library's */
    void *user_ptr;         /* +0x0C: the user's buffer (sdMemBlkSetUserSetPtr) */
    Uint32 user_sz;         /* +0x10: its size */
    void *user_cb;          /* +0x14: the callback when the user's set is done */
    void *user_cb_arg;      /* +0x18: its argument */
    void *real_ptr;         /* +0x1C: the buffer the data really goes to (sdMemBlkSetRealUsePtr) */
    Uint32 real_sz;         /* +0x20: its size */
    void *real_cb;          /* +0x24: the callback when the real use is done */
    void *real_cb_arg;      /* +0x28: its argument */
    Uint8 unk_2C[0x14];     /* +0x2C to +0x3F: the rest of the handle, not used here */
} SdMemBlk;

/* the SH-4 interrupt mask (Sega's set_imask and get_imask, Sh4_mwerks.h; the port has them as its own functions) */
unsigned int get_imask(void);
void set_imask(int level);

/* the library's error trap (sd_sys_err_trap, 8C064510): the routine that failed and its error code */
void sdSysErrTrap(void *routine, Sint32 err);

Sint32 sdMemBlkCheck(SdMemBlk *p);
Sint32 sdMemBlkCreate(SdMemBlk **handle);
Sint32 sdMemBlkGetStat(SdMemBlk *p, Sint32 *stat);
Sint32 sdMemBlkSetStat(SdMemBlk *p, Sint32 stat);
Sint32 sdMemBlkSetPrm(SdMemBlk *p, void *ptr, Uint32 sz, void *cb, void *arg);
Sint32 sdMemBlkSetRealUseAll(SdMemBlk *p, void *ptr, Uint32 sz, void *cb, void *arg);
Sint32 sdMemBlkSetUserSetAll(SdMemBlk *p, void *ptr, Uint32 sz, void *cb, void *arg);
Sint32 sdMemBlkSetRealUsePtr(SdMemBlk *p, void *ptr);
Sint32 sdMemBlkSetRealUseSz(SdMemBlk *p, Uint32 sz);
Sint32 sdMemBlkSetRealUseCallback(SdMemBlk *p, void *cb, void *arg);
Sint32 sdMemBlkSetUserSetPtr(SdMemBlk *p, void *ptr);
Sint32 sdMemBlkSetUserSetSz(SdMemBlk *p, Uint32 sz);
Sint32 sdMemBlkSetUserSetCallback(SdMemBlk *p, void *cb, void *arg);

#endif
