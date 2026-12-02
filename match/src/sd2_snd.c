/* sd2_snd.c: the sound library's sound-wide routines: the effect programs (the FX program and output numbers), the
   master volume, the pan mode and the stop of every sound, the sound memory's clear, and the bank tables of the
   sound memory (sdSndMemBlockAllocate, sdSndMemBlockGetMap) kept in the library's state. The state is sd_state
   (8C12E430); the host commands go out through FUN_8c05eb6c. The sound memory (0xA0800000 and up) is written only
   through the copy routine FUN_8c02b450, given the pointer. */
#include "sd2_snd.h"

/* the host commands of this file (8C12E99C, 8C12E9B0, 8C12E9C4, 8C12E988, 8C12E9D8), in address order */
extern SD2_CMD_BYTE DAT_8c12e99c;
extern SD2_CMD_BYTE DAT_8c12e9b0;
extern SD2_CMD_BYTE DAT_8c12e9c4;
extern Uint32 DAT_8c12e988;
extern SD2_CMD_STOP DAT_8c12e9d8;

/* the bank tables: where a bank type's entries are in the state (tab: the entry's offset, two words, the step per
   bank number), and where the words of the entry are in the sound memory (snd: from the state's +0x9C word, the
   block's base). r is 0 with them set, 1 for a bank number out of range and 2 for a type not known. map: the DRM
   bank allows 16 numbers in the map, 2 in the allocation (the game's two checks). (A macro: no function of its own.) */
#define SD2_BANK_ENTRY(bank_type, bank_num, map, tab, snd, r) \
    do { \
        Sint32 base_, sbase_, step_, limit_; \
        if ((bank_type) == SDE_DATA_TYPE_MIDI_SEQ_BANK) { base_ = 0xB0; sbase_ = 0x000; step_ = 8; limit_ = 16; } \
        else if ((bank_type) == SDE_DATA_TYPE_MIDI_PRG_BANK) { base_ = 0x130; sbase_ = 0x080; step_ = 8; limit_ = 16; } \
        else if ((bank_type) == SDE_DATA_TYPE_MIDI_DRM_BANK) { base_ = 0x340; sbase_ = 0x290; step_ = 8; limit_ = (map) ? 16 : 2; } \
        else if ((bank_type) == SDE_DATA_TYPE_SHOT_BANK) { base_ = 0x1B0; sbase_ = 0x100; step_ = 8; limit_ = 16; } \
        else if ((bank_type) == SDE_DATA_TYPE_PSTM_RING_BUF) { base_ = 0x230; sbase_ = 0x180; step_ = 8; limit_ = 16; } \
        else if ((bank_type) == SDE_DATA_TYPE_FX_PRG_BANK) { base_ = 0x2B0; sbase_ = 0x200; step_ = 0; limit_ = 1; } \
        else if ((bank_type) == SDE_DATA_TYPE_FX_OUT_BANK) { base_ = 0x330; sbase_ = 0x280; step_ = 0; limit_ = 1; } \
        else if ((bank_type) == SDE_DATA_TYPE_FX_PRG_WRK) { base_ = 0x338; sbase_ = 0x288; step_ = 0; limit_ = 1; } \
        else { (r) = 2; base_ = sbase_ = step_ = limit_ = 0; } \
        if (limit_ != 0 && (bank_num) >= limit_) (r) = 1; \
        else if (limit_ != 0) { (r) = 0; (tab) = base_ + (bank_num) * step_; (snd) = sbase_ + (bank_num) * step_; } \
    } while (0)

/* 8C063CF4: the FX program is cleared (host command 0x85) */
SDE_ERR sdSndClearFxPrg(void)
{
    SDE_ERR err = 0;

    if (sd_state == 0) {
        err = SDE_ERR_NO_INIT;
    } else {
        DAT_8c12e988 = 0x85;
        err = FUN_8c05eb6c(&DAT_8c12e988);
    }
    if (err) sdSysErrTrap((void *)0x8C063CF4, err);
    return err;
}

/* 8C0642FC: the FX program and the FX output are set (host commands 0x84 and 0x82; the second only when the first
   was queued). Both numbers must be 0 or more: PRM_OVER_RANGE otherwise */
SDE_ERR sdSndSetFxPrg(Sint8 new_fx_prg_num, Sint8 new_fx_out_num)
{
    SDE_ERR err = 0;

    if (sd_state == 0) {
        err = SDE_ERR_NO_INIT;
    } else if (new_fx_prg_num < 0 || new_fx_out_num < 0) {
        err = SDE_ERR_PRM_OVER_RANGE;
    } else {
        DAT_8c12e99c.id = 0x84;
        DAT_8c12e99c.v = new_fx_prg_num;
        err = FUN_8c05eb6c(&DAT_8c12e99c);
        if (err == 0) {
            DAT_8c12e99c.id = 0x82;
            DAT_8c12e99c.v = new_fx_out_num;
            err = FUN_8c05eb6c(&DAT_8c12e99c);
        }
    }
    if (err) sdSysErrTrap((void *)0x8C0642FC, err);
    return err;
}

/* 8C064388: the master volume (host command 0x81; the volume is kept in four bits up, as the driver takes it) */
SDE_ERR sdSndSetMasterVol(Sint8 vol)
{
    SDE_ERR err = 0;

    if (sd_state == 0) {
        err = SDE_ERR_NO_INIT;
    } else {
        DAT_8c12e9b0.id = 0x81;
        DAT_8c12e9b0.v = (Sint8)(vol << 4);
        err = FUN_8c05eb6c(&DAT_8c12e9b0);
    }
    if (err) sdSysErrTrap((void *)0x8C064388, err);
    return err;
}

/* 8C0643E4: the pan mode (host command 0x8A): mono sends 0xFF, stereo 0; any other mode is PRM_OVER_RANGE */
SDE_ERR sdSndSetPanMode(SDE_PAN_MODE pan_mode)
{
    SDE_ERR err = 0;

    if (sd_state == 0) {
        err = SDE_ERR_NO_INIT;
    } else {
        DAT_8c12e9c4.id = 0x8A;
        if (pan_mode == SDE_PAN_MODE_MONO) {
            DAT_8c12e9c4.v = (Sint8)0xFF;
        } else if (pan_mode == SDE_PAN_MODE_STEREO) {
            DAT_8c12e9c4.v = 0;
        } else {
            err = SDE_ERR_PRM_OVER_RANGE;
            goto trap;
        }
        err = FUN_8c05eb6c(&DAT_8c12e9c4);
    }
trap:
    if (err) sdSysErrTrap((void *)0x8C0643E4, err);
    return err;
}

/* 8C064460: every sound stops: the stop-all host command (0x80, six flags), then each PCM stream port's work (sixteen
   of them, 0x70 bytes apart from the state's first word + 0x2060) is stopped */
SDE_ERR sdSndStopAll(void)
{
    SDE_ERR err = 0;
    Uint32 i;

    if (sd_state == 0) {
        err = SDE_ERR_NO_INIT;
    } else {
        DAT_8c12e9d8.id = 0x80;
        DAT_8c12e9d8.f[0] = 1;
        DAT_8c12e9d8.f[1] = 1;
        DAT_8c12e9d8.f[2] = 1;
        DAT_8c12e9d8.f[3] = 1;
        DAT_8c12e9d8.f[4] = 0;
        DAT_8c12e9d8.f[5] = 0;
        err = FUN_8c05eb6c(&DAT_8c12e9d8);
        if (err == 0) {
            for (i = 0; i < 0x700; i += 0x70) {
                sdPstmStopWrk(*(Uint32 *)sd_state + 0x2060 + i);
            }
        }
    }
    if (err) sdSysErrTrap((void *)0x8C064460, err);
    return err;
}

/* 8C06405C: the sound memory cleared from offset (its size in bytes, rounded up to a word) through the copy routine */
SDE_ERR sdSndMemClear(Sint32 offset, Sint32 size)
{
    if (size < 0) size += 3;
    FUN_8c02b450(DAT_8c0da828, (Uint8 *)0xA0800000 + offset, 4, size >> 2, 0, 1);
    return 0;
}

/* 8C0641FC: one word written to the sound memory at addr (an offset, a multiple of 4 below 0x800000); the address
   error otherwise. Through the copy routine. */
SDE_ERR sdSndMemWriteWord(Uint32 addr, Uint32 value)
{
    SDE_ERR err = 0;
    Uint32 word = value;

    if ((addr & 3) != 0) {
        err = SDE_ERR_SND_MEM_ADR_ERR;
    } else if ((Sint32)addr < 0x800000) {
        FUN_8c02b450(&word, (Uint8 *)0xA0800000 + addr, 4, 1, 0, 0);
    }
    return err;
}

/* 8C063D48: a bank's sound memory address and size: written to its table entry in the state, and the entry's two
   words to the sound memory (through sdSndMemWriteWord, at state +0x9C plus the entry's place). NO_INIT without the
   state, BANK_ILLEGAL_NUM for a number out of range or below 0, BANK_ILLEGAL_TYPE for a type not known */
SDE_ERR sdSndMemBlockAllocate(SDE_DATA_TYPE bank_type, Sint8 bank_num, Sint32 allocate_ptr, Sint32 allocate_sz)
{
    Sint32 tab = 0, snd = 0;
    Sint32 r;
    Uint32 *entry;

    if (sd_state == 0) return SDE_ERR_NO_INIT;
    if (bank_num < 0) return SDE_ERR_BANK_ILLEGAL_NUM;
    SD2_BANK_ENTRY(bank_type, bank_num, 0, tab, snd, r);
    if (r == 2) return SDE_ERR_BANK_ILLEGAL_TYPE;
    if (r == 1) return SDE_ERR_BANK_ILLEGAL_NUM;
    sdSndMemWriteWord(*(Uint32 *)((Uint8 *)sd_state + 0x9C) + snd, allocate_ptr);
    sdSndMemWriteWord(*(Uint32 *)((Uint8 *)sd_state + 0x9C) + snd + 4, allocate_sz);
    entry = (Uint32 *)((Uint8 *)sd_state + tab);
    entry[0] = allocate_ptr;
    entry[1] = allocate_sz;
    return 0;
}

/* 8C063D44: the same as sdSndMemBlockAllocate (the game's routine is a jump to it) */
SDE_ERR sdSndMemAllocateBank(SDE_DATA_TYPE bank_type, Sint8 bank_num, Sint32 allocate_ptr, Sint32 allocate_sz)
{
    return sdSndMemBlockAllocate(bank_type, bank_num, allocate_ptr, allocate_sz);
}

/* 8C063EE4: a bank's sound memory address and size (its table entry's two words) into *allocate_ptr and
   *allocate_sz. NO_INIT, PTR_NULL (a null pointer), PRM_OVER_RANGE (a null size pointer) and BANK_ILLEGAL_NUM write
   nothing; a type not known writes 0 and -1 and is BANK_ILLEGAL_TYPE */
SDE_ERR sdSndMemBlockGetMap(const SDE_DATA_TYPE bank_type, const Sint8 bank_num, Sint32 *allocate_ptr, Sint32 *allocate_sz)
{
    SDE_ERR err = 0;
    Sint32 tab = 0, snd = 0;
    Sint32 r;

    if (sd_state == 0) {
        err = SDE_ERR_NO_INIT;
    } else if (allocate_ptr == 0) {
        err = SDE_ERR_PTR_NULL;
    } else if (allocate_sz == 0) {
        err = SDE_ERR_PRM_OVER_RANGE;
    } else if (bank_num < 0) {
        err = SDE_ERR_BANK_ILLEGAL_NUM;
    } else {
        SD2_BANK_ENTRY(bank_type, bank_num, 1, tab, snd, r);
        if (r == 0) {
            *allocate_ptr = *(Sint32 *)((Uint8 *)sd_state + tab);
            *allocate_sz = *(Sint32 *)((Uint8 *)sd_state + tab + 4);
        } else if (r == 2) {
            *allocate_ptr = 0;
            *allocate_sz = -1;
            err = SDE_ERR_BANK_ILLEGAL_TYPE;
        } else {
            err = SDE_ERR_BANK_ILLEGAL_NUM;
        }
    }
    if (err) sdSysErrTrap((void *)0x8C063EE4, err);
    return err;
}
