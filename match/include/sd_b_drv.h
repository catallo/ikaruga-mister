/* sd_b_drv.h: the sound library's set routines for the sound driver's ports (Sega's sg_sd2, the sdDrv*Set* routines):
   the MIDI sequence's speed and each MIDI, PCM stream (PSTM) and one-shot (SHOT) port's pan, pitch and volume. Each
   builds one command in sd_b_cmd_buf and queues it (FUN_8c05eb6c). A MIDI port is one handle byte; a PSTM port is a
   handle byte of the library's port table (sd_state +4), whose slots the routine sets one by one. */
#ifndef SD_B_DRV_H
#define SD_B_DRV_H

#include "sd_b_host.h"

/* a PSTM port's record in the library's port table: 0x2A0 bytes; the count of its slots (signed) at +9, and the
   library's slot number of each slot at +0x21C */
typedef struct SdPort {
    Uint8 unk_00[9];
    Sint8 num;              /* +9 */
    Uint8 unk_0A[0x212];
    Uint8 slot[0x84];       /* +0x21C */
} SdPort;

#define SD_B_PORTS  (*(SdPort **)((Uint8 *)sd_state + 4))

/* the ten commands the set routines build, 20 bytes each, from 8C12E364: MIDI speed, MIDI pan, MIDI pitch, MIDI volume,
   PSTM pan, PSTM pitch, PSTM volume, SHOT pan, SHOT pitch, SHOT volume */
extern SdHostCmd sd_b_cmd_buf[10];

/* the routines of this file, in address order */
Sint32 sdDrvMidiSeqSetSpeed(Uint8 *p, Sint16 speed);            /* 8C05E13C */
Sint32 sdDrvMidiSetPan(Uint8 *p, Sint8 pan);                    /* 8C05E1C4 */
Sint32 sdDrvMidiSetPitch(Uint8 *p, Sint16 pitch);               /* 8C05E23C */
Sint32 sdDrvMidiSetVol(Uint8 *p, Sint8 vol);                    /* 8C05E2C0 */
Sint32 sdDrvPstmSetPan(Sint8 *h, Sint8 slot, Sint8 pan);        /* 8C05E338 */
Sint32 sdDrvPstmSetPitch(Sint8 *h, Sint8 slot, Sint16 pitch);   /* 8C05E3F8 */
Sint32 sdDrvPstmSetVol(Sint8 *h, Sint8 slot, Sint8 vol);        /* 8C05E4E8 */
Sint32 sdDrvShotSetPan(Uint8 *p, Sint8 pan);                    /* 8C05E5A8 */
Sint32 sdDrvShotSetPitch(Uint8 *p, Sint16 pitch);               /* 8C05E620 */
Sint32 sdDrvShotSetVol(Uint8 *p, Sint8 vol);                    /* 8C05E6A4 */

/* the public routines the set routines name in their error trap (Sega's) */
void sdPstmSetPan();                                            /* 8C0626D0 */
void sdPstmSetPitch();                                          /* 8C06283C */
void sdPstmSetVol();                                            /* 8C0629A8 */

#endif
