/* sd_h_pstm.h: the sound library's PCM stream (PSTM) ports (Sega's sg_sd2, the sdPstm* routines; match/src/sd_h_pstm_*.c,
   tests in match/tests/sd_h_pstm_*.py). A port's record is in the library's port table (sd_state +4): 0x2A0 bytes a port,
   its slot count (signed) at +9 and the library's slot numbers at +0x21C; the per-slot volume, pan and pitch are the
   targets (+0x8C), the current values (+0x10C) and the steps (+0x18C), 0x20 bytes a slot (volume at +0, pan at +4, pitch
   at +0x18). A port's handle is its work in the state's PSTM area (the first word of sd_state points at the area): 0x70
   bytes a port, the port number at byte 0 and the server flag at +0x6C; the area's server flags are at +0x20CC. */
#ifndef SD_H_PSTM_H
#define SD_H_PSTM_H

#include <sg_sd.h>
#include "sd_state.h"

#define SD_H_PSTM_PORT_SZ   0x2A0       /* a port's record in the table */
#define SD_H_PSTM_WORK_SZ   0x70        /* a port's work in the PSTM area (the handle) */

/* the port table's record of a port number (sd_state +4), and the PSTM area (sd_state's first word) */
#define SD_H_PSTM_REC(port)  (*(Uint8 **)((Uint8 *)sd_state + 4) + (Sint32)(port) * SD_H_PSTM_PORT_SZ)
#define SD_H_PSTM_AREA()     (*(Uint8 **)sd_state)

/* fields of a record and of a work, by offset */
#define SD_H_I32(p, off)     (*(Sint32 *)((Uint8 *)(p) + (off)))
#define SD_H_S8(p, off)      (*(Sint8 *)((Uint8 *)(p) + (off)))

/* a slot's value in the record: the target, the current value and the step, slot i, field f (0 volume, 4 pan, 0x18 pitch) */
#define SD_H_TGT(rec, i, f)  SD_H_I32(rec, 0x8C + 0x20 * (i) + (f))
#define SD_H_CUR(rec, i, f)  SD_H_I32(rec, 0x10C + 0x20 * (i) + (f))
#define SD_H_STEP(rec, i, f) SD_H_I32(rec, 0x18C + 0x20 * (i) + (f))

/* the host command that stops one slot of a port (8C12E510): its word (0x22), then the slot number (+4) */
typedef struct {
    Uint32 id;
    Sint8 slot;
} SD_H_CMD_PSTM_SLOT;
extern SD_H_CMD_PSTM_SLOT DAT_8c12e510;

/* the transfers' records (sdPstmTransferWaveData): 0x40 bytes a port (0x10 a slot, 8C12E524): +0 the valid flag, +8 the memory
   block, +0xC the flag that the sound memory's first block is set (see sd_h_pstm_xfer.c) */
extern Uint8 DAT_8c12e524[];

/* the sound library's callees of other files, and the routines of sg_sd.h's set that these files need; where their own
   headers would clash (sd_b_drv.h's and sd2_sys.h's K&R prototypes), they are declared here */
SDE_ERR FUN_8c05eb6c(void *cmd);                                     /* 8C05EB6C: queues one host command */
void sdSysErrTrap(void *routine, Sint32 err);                       /* 8C064510 */
SDE_ERR sdUtilCalculationFade(Sint32 start, Sint32 end, Sint32 time, Sint32 *out);   /* 8C064AA4 */
SDE_ERR sdPstmOnMemServer(void *work);                              /* 8C061D5C: the sound memory's part of the server */
void sdPstmOnMemStop(void *work);                                   /* 8C061F2C */
SDE_ERR sdPstmStopWrk(SDPSTM handle);                               /* 8C062BC4: the port's work stopped (sd_h_pstm_stop.c) */
Sint32 sdDrvPstmSetPan(Sint8 *h, Sint8 slot, Sint8 pan);            /* 8C05E338 */
Sint32 sdDrvPstmSetPitch(Sint8 *h, Sint8 slot, Sint16 pitch);       /* 8C05E3F8 */
Sint32 sdDrvPstmSetVol(Sint8 *h, Sint8 slot, Sint8 vol);            /* 8C05E4E8 */
Sint32 sdMemBlkGetRealUseSz(SDMEMBLK p, Uint32 *sz);                /* 8C05F3B8 */
Sint32 sdMemBlkSetRealUseCallback(SDMEMBLK p, void *cb, void *arg); /* 8C05FB88 */
Sint32 sdMemBlkGetUserSetCallback(SDMEMBLK p, void **cb, void **arg); /* 8C05F4A8 */
Sint32 sd_memblk_exec_real_trap(SDMEMBLK p);                        /* 8C05F2FC */
void FUN_8c064170(Sint32 addr, Sint32 *out);                        /* 8C064170: the sound memory's helper */
Sint32 sd_pstm_xfer_real_cb(void *rec);                            /* 8C062E32: the transfer's real use callback */
void FUN_8c064254(Sint32 addr, Sint32 v);                           /* 8C064254: the sound memory's helper */

#endif
