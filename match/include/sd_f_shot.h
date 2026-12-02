/* sd_f_shot.h: the one-shot ports of the sound library (Sega's sg_sd2, the sdShot* routines, 8C0635C8 to 8C063CA8):
   the port handle's record (SDSHOT, sg_sd.h, is a pointer to it: the port's number is its first byte, its release
   mode +0x68), the library's state fields these routines read by offset (sd_state, sd2_sys.h), and the host commands
   they stage for FUN_8c05eb6c (the host command queue). The routines of each file are in its own .c (sd_f_shot_*.c). */
#ifndef SD_F_SHOT_H
#define SD_F_SHOT_H

#include "sd2_sys.h"

/* the library's state, by offset: +0x35 the number of one-shot slots (8 by default), +0x38 the number of ports open,
   +0x94 the address of the one-shot ports' records in the sound memory's driver table (each 0x40 bytes) */
#define SD_F_STATE_U8(off)   (*(Uint8 *)((Uint8 *)sd_state + (off)))
#define SD_F_STATE_U32(off)  (*(Uint32 *)((Uint8 *)sd_state + (off)))

/* sdModuleOpen (8C0615C8): opens a module's port for a handle; the tag is the module's (SDD_CHAR32('S','H','O','T')) */
#define SD_F_MODULE_SHOT  0x544F4853u
SDE_ERR sdModuleOpen(void *handle, Uint32 tag);

/* a one-shot port's handle, its record's first bytes: the port number (byte 0) and the release mode (word at +0x68) */
#define SD_F_SHOT_PORT(h)     (*(Sint8 *)(h))     /* signed: the game's mov.b sign-extends it */
#define SD_F_SHOT_RELEASE(h)  (*(Uint32 *)((Uint8 *)(h) + 0x68))

/* the status readers of a one-shot port (sd_f_shot_get.c): each reads one field of the port's record in the sound
   memory (the driver's table at sd_state +0x94, 0x40 bytes a port) into the pointer; sdShotGetStat (sg_sd.h's
   SDS_SHOT_STAT) calls them all */
SDE_ERR sdShotGetErr(SDSHOT handle, Uint32 *err);
SDE_ERR sdShotGetFlg(SDSHOT handle, Uint32 *flg);
SDE_ERR sdShotGetVol(SDSHOT handle, Sint8 *vol);
SDE_ERR sdShotGetPan(SDSHOT handle, Sint8 *pan);
SDE_ERR sdShotGetPitch(SDSHOT handle, Sint16 *pitch);
SDE_ERR sdShotGetFxInLev(SDSHOT handle, Sint8 *fx_lev);
SDE_ERR sdShotGetDrctLev(SDSHOT handle, Sint8 *drct_lev);

/* the default parameters of a port (sd_f_shot_prm.c) */
SDE_ERR sdShotSetDefaultPrm(SDSHOT handle);

#endif
