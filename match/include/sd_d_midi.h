/* sd_d_midi.h: the sound library's MIDI port routines (Sega's sg_sd2 sdMidi*: match/src/sd_d_midi.c, tests in
   match/tests/sd_d_midi.py). A MIDI port is a handle (SDMIDI): a pointer to its 0x70-byte block in the library's
   state, whose first byte is the port's slot number (the slot table at state +0x94 has 0x40 bytes a slot). The
   state's fields are read by offset here (the layout of sd_memblk.h's SdState is kept). */
#ifndef SD_D_MIDI_H
#define SD_D_MIDI_H

#include "sdk.h"
#include "sd_memblk.h"

typedef struct SdMidiPort {
    Sint8 slot;             /* +0x00: the slot number (the slot table's index) */
    Uint8 unk_01[0x43];
    Uint32 f44;             /* +0x44: nonzero sets the 0x04 flag (sdMidiGetFlg) */
    Uint32 f48;             /* +0x48: nonzero sets 0x10 */
    Uint8 unk_4C[0x10];
    Uint32 f5c;             /* +0x5C: nonzero sets 0x20 */
    Uint32 f60;             /* +0x60: nonzero sets 0x08 */
    Uint8 unk_64[0x08];
    Uint32 open;            /* +0x6C: 1 while the port is open (sdMidiOpen) */
} SdMidiPort;

typedef SdMidiPort *SDMIDI;

/* the library's state as the MIDI routines read it: the port blocks, the slot table and the flags at +0xAC */
typedef struct SdMidiState {
    Uint8 *ports;           /* +0x00: the port blocks: port i at +0xE0 + 0x70 * i */
    Uint8 unk_04[0x90];
    Uint8 *slots;           /* +0x94: the slot table, 0x40 bytes a slot */
    Uint8 unk_98[0x14];
    Uint8 ac;               /* +0xAC: a state byte (2 for the flags of sdMidiGetErr) */
    Uint8 ad;               /* +0xAD */
    Uint8 ae;               /* +0xAE */
} SdMidiState;

/* the host command the MIDI routines queue (sdMidiResetPrm, sdMidiSeqContinue): a command word, then the port's slot */
typedef struct SdMidiCmd {
    Uint32 id;              /* +0: 0xE for sdMidiResetPrm, 4 for sdMidiSeqContinue */
    Sint8 slot;             /* +4 */
} SdMidiCmd;

extern SdMidiCmd sd_midi_cmd_reset;     /* 8C12E458 */
extern SdMidiCmd sd_midi_cmd_cont;      /* 8C12E46C */
extern Uint8 sd_midi_prm_def[32];       /* 8C0DA7C8: the default parameters a port's handle gets */

/* the interrupt mask as Sega's sdMidiOpen and sdMidiClose set it (Sh4_mwerks.h: get_imask, set_imask) */
unsigned int get_imask(void);
void set_imask(int level);

/* routines of other ranges that these call (their addresses in the names files) */
Sint32 sdMidiSeqStop(SDMIDI handle);                 /* 8C060C34 */
Sint32 sdMidiSeqGetSpeed(SDMIDI handle, void *out);  /* 8C060904 */
Sint32 sdMidiSeqGetCurAdr(SDMIDI handle, void *out); /* 8C060884 */
Sint32 sdMidiSeqGetTotalBeatTime(SDMIDI handle, void *out); /* 8C06098C */
Sint32 sdModuleOpen(void *handle, Uint32 tag);       /* 8C0615C8 */
Sint32 sdModuleClose(SDMIDI handle);                 /* 8C06158C */
Sint32 FUN_8c05eb6c(void *cmd);                      /* 8C05EB6C: queues a host command */
void FUN_8c0640ec(Uint8 *slot, Uint8 *out);          /* 8C0640EC: reads a byte of a slot */
void FUN_8c06409c(Uint8 *slot, Uint16 *out);         /* 8C06409C: reads a halfword of a slot */
void FUN_8c064128(Uint8 *slot, Uint16 *out);         /* 8C064128: reads a halfword of a slot */
void FUN_8c0641c0(Uint8 *slot, Uint8 *out);          /* 8C0641C0: reads the 8 bytes of a slot */

/* the routines of this file, in address order */
Sint32 sdMidiClose(SDMIDI handle);
Sint32 sdMidiCloseAll(void);
Sint32 sdMidiGetDrctLev(SDMIDI handle, Sint8 *out);
Sint32 sdMidiGetErr(SDMIDI handle, Uint32 *err);
Sint32 sdMidiGetFlg(SDMIDI handle, Uint32 *flags);
Sint32 sdMidiGetFxInLev(SDMIDI handle, Sint8 *out);
Sint32 sdMidiGetPan(SDMIDI handle, Sint8 *out);
Sint32 sdMidiGetPitch(SDMIDI handle, Sint16 *out);
Sint32 sdMidiGetStat(SDMIDI handle, Uint16 *stat);
Sint32 sdMidiGetVol(SDMIDI handle, Sint8 *out);
Sint32 sdMidiOpen(SDMIDI *handle);
Sint32 sdMidiResetPrm(SDMIDI handle);
Sint32 sdMidiPrmDefault(SDMIDI handle);             /* 8C0607AC (FUN_8c0607ac): the port's defaults */
Sint32 sdMidiSeqContinue(SDMIDI handle);

#endif
