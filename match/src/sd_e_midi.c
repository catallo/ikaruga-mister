/* sd_e_midi.c: the sound library's MIDI sequence queries (Sega's sg_sd2): a port's sequence current address, its speed
   and its total beat time. Each is a word of the sound memory, read through FUN_8c06409c or FUN_8c064170 (the sound
   memory's reads: an aligned offset below 0x800000, the word copied out) from the port's record. The errors go to
   the library's trap (sdSysErrTrap). */
#include "sd_e_midi.h"

/* the sound memory's word reads (sd2_snd.h's neighbours, not yet named): the offset, and the place the word goes */
extern SDE_ERR FUN_8c06409c(Uint32 offset, void *dst);
extern SDE_ERR FUN_8c064170(Uint32 offset, void *dst);
/* the host command queue (FUN_8c05eb6c, sd2_sys.h) and the commands' staging words (8C12E480, 8C12E4BC) */
extern SD2_CMD_PORT DAT_8c12e480, DAT_8c12e4a8, DAT_8c12e4d0;
extern Uint32 DAT_8c12e4bc;
extern SD2_CMD_PLAY DAT_8c12e494;

/* 8C060884: the current address of the port's sequence (the record's +0x1C): NO_INIT without the library, HANDLE_NULL
   for a null handle, PTR_NULL for a null cur_adr */
SDE_ERR sdMidiSeqGetCurAdr(const SDMIDI handle, Sint32 *cur_adr)
{
    SDE_ERR err = 0;
    Sint32 v;

    if (sd_state == 0) {
        err = SDE_ERR_NO_INIT;
    } else if (handle == 0) {
        err = SDE_ERR_HANDLE_NULL;
    } else if (cur_adr == 0) {
        err = SDE_ERR_PTR_NULL;
    } else {
        FUN_8c06409c(*(Sint8 *)handle * 0x40 + *(Uint32 *)((Uint8 *)sd_state + 0x94) + 0x1C, &v);
        *cur_adr = v;
    }
    if (err) sdSysErrTrap((void *)0x8C060884, err);
    return err;
}

/* 8C060904: the speed of the port's sequence (the record's +0x14, a halfword with 0x8000 added): NO_INIT, HANDLE_NULL,
   PTR_NULL as above */
SDE_ERR sdMidiSeqGetSpeed(const SDMIDI handle, Sint16 *speed)
{
    SDE_ERR err = 0;
    Sint16 v[2];

    if (sd_state == 0) {
        err = SDE_ERR_NO_INIT;
    } else if (handle == 0) {
        err = SDE_ERR_HANDLE_NULL;
    } else if (speed == 0) {
        err = SDE_ERR_PTR_NULL;
    } else {
        FUN_8c06409c(*(Sint8 *)handle * 0x40 + *(Uint32 *)((Uint8 *)sd_state + 0x94) + 0x14, v);
        *speed = (Sint16)(v[0] - 0x8000);
    }
    if (err) sdSysErrTrap((void *)0x8C060904, err);
    return err;
}

/* 8C06098C: the total beat time of the port's sequence (the record's +0x20): NO_INIT, HANDLE_NULL; the pointer is not
   checked */
SDE_ERR sdMidiSeqGetTotalBeatTime(const SDMIDI handle, Uint32 *total_beat_time)
{
    SDE_ERR err = 0;
    Sint32 v;

    if (sd_state == 0) {
        err = SDE_ERR_NO_INIT;
    } else if (handle == 0) {
        err = SDE_ERR_HANDLE_NULL;
    } else {
        FUN_8c064170(*(Sint8 *)handle * 0x40 + *(Uint32 *)((Uint8 *)sd_state + 0x94) + 0x20, &v);
        *total_beat_time = v;
    }
    if (err) sdSysErrTrap((void *)0x8C06098C, err);
    return err;
}

/* 8C0609FC: pauses the port's sequence: the command (word 3, the port's first byte, and 1 unless the handle's +0x68 is
   1) is queued. NO_INIT, HANDLE_NULL (for a null handle) as above */
SDE_ERR sdMidiSeqPause(SDMIDI handle)
{
    SDE_ERR err = 0;

    if (sd_state == 0) {
        err = SDE_ERR_NO_INIT;
    } else if (handle == 0) {
        err = SDE_ERR_HANDLE_NULL;
    } else {
        DAT_8c12e480.id = 3;
        DAT_8c12e480.port = *(Sint8 *)handle;
        DAT_8c12e480.b = *(Sint32 *)((Uint8 *)handle + 0x68) != 1;
        err = FUN_8c05eb6c(&DAT_8c12e480);
    }
    if (err) sdSysErrTrap((void *)0x8C0609FC, err);
    return err;
}

/* 8C060C34: stops the port's sequence: the command (word 2, the port's first byte, and 1 unless the handle's +0x68 is
   1) is queued. NO_INIT, HANDLE_NULL as above */
SDE_ERR sdMidiSeqStop(SDMIDI handle)
{
    SDE_ERR err = 0;

    if (sd_state == 0) {
        err = SDE_ERR_NO_INIT;
    } else if (handle == 0) {
        err = SDE_ERR_HANDLE_NULL;
    } else {
        DAT_8c12e4a8.id = 2;
        DAT_8c12e4a8.port = *(Sint8 *)handle;
        DAT_8c12e4a8.b = *(Sint32 *)((Uint8 *)handle + 0x68) != 1;
        err = FUN_8c05eb6c(&DAT_8c12e4a8);
    }
    if (err) sdSysErrTrap((void *)0x8C060C34, err);
    return err;
}

/* 8C060CB8: stops every port's sequence: the command (word 15) is queued. NO_INIT without the library */
SDE_ERR sdMidiSeqStopAll(void)
{
    SDE_ERR err = 0;

    if (sd_state == 0) {
        err = SDE_ERR_NO_INIT;
    } else {
        DAT_8c12e4bc = 15;
        err = FUN_8c05eb6c(&DAT_8c12e4bc);
    }
    if (err) sdSysErrTrap((void *)0x8C060CB8, err);
    return err;
}

/* 8C060F20: sets the port's effect input level: the command (word 10, the port's first byte, the level less 0x80) is
   queued, and when it is queued the handle's levels (+0x14 and +0x34) take the level, its +0x54 is cleared. The level is
   a signed byte. NO_INIT, HANDLE_NULL as above */
SDE_ERR sdMidiSetFxInLev(SDMIDI handle, const Sint8 fx_lev)
{
    SDE_ERR err = 0;

    if (sd_state == 0) {
        err = SDE_ERR_NO_INIT;
    } else if (handle == 0) {
        err = SDE_ERR_HANDLE_NULL;
    } else {
        DAT_8c12e4d0.b = fx_lev - 0x80;
        DAT_8c12e4d0.id = 10;
        DAT_8c12e4d0.port = *(Sint8 *)handle;
        err = FUN_8c05eb6c(&DAT_8c12e4d0);
        if (err == 0) {
            *(Sint32 *)((Uint8 *)handle + 0x14) = fx_lev;
            *(Sint32 *)((Uint8 *)handle + 0x34) = fx_lev;
            *(Uint32 *)((Uint8 *)handle + 0x54) = 0;
        }
    }
    if (err) sdSysErrTrap((void *)0x8C060F20, err);
    return err;
}

/* 8C060A80: plays a sequence of the port: NO_INIT, HANDLE_NULL; PRM_OVER_RANGE for a negative bank, list or priority or
   a priority above 0x1F. The bank's sound memory map (sdSndMemBlockGetMap, the sequence bank's type) must give a block
   (BANK_NO_MAPPING otherwise); the play command (the port, the bank, the list, the priority << 3) is queued. */
SDE_ERR sdMidiSeqPlay(SDMIDI handle, const Sint8 bank_num, const Sint8 data_num, const Sint8 priority)
{
    SDE_ERR err = 0;
    Sint32 map_ptr, map_sz;

    if (sd_state == 0) {
        err = SDE_ERR_NO_INIT;
    } else if (handle == 0) {
        err = SDE_ERR_HANDLE_NULL;
    } else if (bank_num < 0 || data_num < 0 || priority < 0 || priority > 0x1F) {
        err = SDE_ERR_PRM_OVER_RANGE;
    } else {
        err = sdSndMemBlockGetMap((SDE_DATA_TYPE)0x42534D53, bank_num, &map_ptr, &map_sz);
        if (err == 0) {
            if (map_ptr == 0 || map_sz == 0) {
                err = SDE_ERR_BANK_NO_MAPPING;
            } else {
                DAT_8c12e494.id = 1;
                DAT_8c12e494.prio = priority << 3;
                DAT_8c12e494.port = *(Sint8 *)handle;
                DAT_8c12e494.bank = bank_num;
                DAT_8c12e494.list = data_num;
                err = FUN_8c05eb6c(&DAT_8c12e494);
            }
        }
    }
    if (err) sdSysErrTrap((void *)0x8C060A80, err);
    return err;
}
