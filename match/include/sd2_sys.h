/* sd2_sys.h: the sound library's system routines (match/src/sd2_sys.c, tests in match/tests/sd2_sys.py): the host
   command staging buffers the routines fill before FUN_8c05eb6c queues them, and the interrupt-mask save/restore
   that Sega's routines do with the SH's SR (STC/LDC in the game's compiler; nothing on the host). The library's
   state is sd_state (SdState *, 8C12E430, in sd_state.h, which this includes): the fields past its first part are
   read by offset, as (Uint8 *)sd_state + offset. */
#ifndef SD2_SYS_H
#define SD2_SYS_H

#include <sg_sd.h>
#include "sdk.h"
#include "sd_state.h"

/* the library's state beyond SdState's first part, as the second half of the library reads it by offset */
extern Sint32 DAT_8c12e42c;             /* 8C12E42C: 1 while the library runs (sd_state set) */

/* the host command the library sends (FUN_8c05eb6c queues it): a 32-bit command word, then its bytes */
typedef struct {
    Uint32 id;                          /* +0: the command (0x8D for the slot numbers) */
    Sint8 a;                            /* +4 */
    Sint8 b;                            /* +5 */
    Sint8 c;                            /* +6 */
} SD2_CMD_SLOTS;

/* the library's routines and callees in other ranges: unprototyped where a caller passes what its callee ignores or
   reads from a register it does not set (the game's calling is kept as it is) */
SDE_ERR FUN_8c05eb6c(void *cmd);        /* the host command queue: queues one command (8C05EB6C) */
SDE_ERR sdHostCmdServer();              /* 8C05EB10: serves the host command queue once (r4: the mode, when passed) */
SDE_ERR sdMemBlkServer();               /* 8C05FA68 */
Sint32 sdMidiServer(void);                    /* 8C060D04 */
void sdShotServer();                    /* 8C063838 */
void sdPstmServer();                    /* 8C062398 */

/* the interrupt mask as the library sets it: the SH's SR bits 4 to 7 (IMASK) are saved and set to 15 (every
   interrupt masked) at the start of a routine and put back at its end. The macros are the game's compiler's
   inline asm; the host build has no SR. im is a Uint32 local. */
#ifdef __MWERKS__
#define SD2_IMASK_MAX(im)  { register Uint32 sr_ = 0; asm { STC SR, sr_ }; (im) = (sr_ >> 4) & 0x0F; \
                             sr_ = (sr_ & 0xFFFFFF0F) | (0x0F << 4); asm { LDC sr_, SR }; }
#define SD2_IMASK_SET(im)  { register Uint32 sr_ = 0; asm { STC SR, sr_ }; \
                             sr_ = (sr_ & 0xFFFFFF0F) | (((im) & 0x0F) << 4); asm { LDC sr_, SR }; }
#else
#define SD2_IMASK_MAX(im)  ((im) = 0)
#define SD2_IMASK_SET(im)  ((void)(im))
#endif

/* the library's routines of this file, in address order */
void sdSysErrTrap(void *routine, Sint32 err);
SDE_ERR sdSysSetErrCallback(const SD_ERR_CALLBACK_FUNC callback);
SDE_ERR sdSysG2DmaGetSoftInterrupt(Uint32 *value);
SDE_ERR sdSysG2DmaSetSoftInterrupt(Uint32 value);
SDE_ERR sdSysHostCmdBufFlush(const SDE_HOST_CMD_FLUSH_MODE mode);
SDE_ERR sdSysHostCmdOnce(void);
SDE_ERR sdSysServer(void);
void sdSysVsyncServer(void);
SDE_ERR sdSysSetSlotNum(const Sint32 midi_slot_num, const Sint32 shot_slot_num, const Sint32 pstm_slot_num);
SDE_ERR sdSysFinish(void);
SDE_ERR sdSysInit(void);
SDE_ERR sdUtilCalculationFade(Sint32 start, Sint32 end, Sint32 time, Sint32 *out);

#endif
