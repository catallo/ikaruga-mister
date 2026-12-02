/* sd_k_midi_server.h: the sound library's MIDI server (Sega's sg_sd2 sdMidiServer, match/src/sd_k_midi_server.c, tests in
   match/tests/sd_k_midi_server.py): one port block of the library's work area, 0x70 bytes, with the four ramps each port
   steps every frame (volume, pan, sequence speed, pitch: each a level, a current value and a step), and the driver's
   set routines the server calls. The work area is the first word of the library's state (sd_state, sd_state.h). */
#ifndef SD_K_MIDI_SERVER_H
#define SD_K_MIDI_SERVER_H

#include "sdk.h"
#include "sd_state.h"

/* a MIDI port's block: port i is at the work area's +0xE0 + 0x70 * i. The ramps are at their own offsets (the
   game's layout); the open flag (+0x6C) is 1 while the port is open. */
typedef struct SdMidiServerPort {
    Sint8 slot;                 /* +0x00 */
    Uint8 unk_01[3];
    Sint32 vol_lev;             /* +0x04: the volume's level (the target) */
    Sint32 pan_lev;             /* +0x08: the pan's level */
    Uint8 unk_0C[0x10];
    Sint32 pitch_lev;           /* +0x1C: the pitch's level */
    Sint32 speed_lev;           /* +0x20: the sequence speed's level */
    Sint32 vol_cur;             /* +0x24: the volume's current value */
    Sint32 pan_cur;             /* +0x28: the pan's current value */
    Uint8 unk_2C[0x10];
    Sint32 pitch_cur;           /* +0x3C: the pitch's current value */
    Sint32 speed_cur;           /* +0x40: the speed's current value */
    Sint32 vol_step;            /* +0x44: the volume's step per frame (0: none) */
    Sint32 pan_step;            /* +0x48: the pan's step per frame */
    Uint8 unk_4C[0x10];
    Sint32 pitch_step;          /* +0x5C: the pitch's step per frame */
    Sint32 speed_step;          /* +0x60: the speed's step per frame */
    Uint8 unk_64[8];
    Sint32 open;                /* +0x6C: 1 while the port is open (sdMidiOpen) */
} SdMidiServerPort;

/* the driver's set routines the server calls (sd_b_drv.c); their own addresses are in the names files */
Sint32 sdDrvMidiSeqSetSpeed(Uint8 *p, Sint16 speed);    /* 8C05E13C */
Sint32 sdDrvMidiSetPan(Uint8 *p, Sint8 pan);            /* 8C05E1C4 */
Sint32 sdDrvMidiSetPitch(Uint8 *p, Sint16 pitch);       /* 8C05E23C */
Sint32 sdDrvMidiSetVol(Uint8 *p, Sint8 vol);            /* 8C05E2C0 */
void sdSysErrTrap(void *routine, Sint32 err);           /* 8C064510 */

/* the routine of this file */
Sint32 sdMidiServer(void);                              /* 8C060D04 */

#endif
