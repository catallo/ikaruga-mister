/* sd_f_shot_get.c: the status readers of a one-shot port (Sega's sg_sd2: sdShotGetCurAdr, sdShotGetDrctLev, sdShotGetErr,
   sdShotGetFlg, sdShotGetFxInLev, sdShotGetPan, sdShotGetPitch, sdShotGetTotalSmpFrame, sdShotGetVol). Each reads one
   field of the port's record in the sound memory: the record is at the driver's table (sd_state +0x94) plus the port's
   number times 0x40, and the field at an offset in it. The sound memory is read by the helpers FUN_8c0640ec (a byte),
   FUN_8c06409c and FUN_8c064170 (a word), FUN_8c064128 (a halfword) and FUN_8c0641c0 (a byte, as FUN_8c0640ec). Ours
   passes the destination in the register the helper reads it from (the helpers copy into it), as the game does. */
#include "sd_f_shot.h"

/* the sound memory's readers (the helpers of the sound library: the destination is the second argument) */
extern Uint32 FUN_8c0640ec(Uint32 addr, void *dst);
extern Uint32 FUN_8c06409c(Uint32 addr, void *dst);
extern Uint32 FUN_8c064128(Uint32 addr, void *dst);
extern Uint32 FUN_8c064170(Uint32 addr, void *dst);
extern Uint32 FUN_8c0641c0(Uint32 addr, void *dst);

/* the address of a port's record field at off, in the sound memory */
#define SD_F_SHOT_REC(h, off)  ((Uint32)SD_F_SHOT_PORT(h) * 0x40 + SD_F_STATE_U32(0x94) + (off))

/* a field of the port's handle (the record the library keeps for the port: its flags are read from it) */
#define SD_F_SHOT_HFIELD(h, off)  (*(Uint32 *)((Uint8 *)(h) + (off)))

/* 8C062FE0: the current sample address is not read here: it is set to 0 (when the pointer is not null) */
SDE_ERR sdShotGetCurAdr(SDSHOT handle, Sint32 *cur_smp_adr)
{
    SDE_ERR err = 0;

    if (sd_state == 0) {
        err = SDE_ERR_NO_INIT;
    } else if (handle == 0) {
        err = SDE_ERR_HANDLE_NULL;
    } else if (cur_smp_adr != 0) {
        *cur_smp_adr = 0;
    }
    if (err) sdSysErrTrap((void *)0x8C062FE0, err);
    return err;
}

/* 8C063034: the direct level of a port (the byte in the sound memory, less 0x80) */
SDE_ERR sdShotGetDrctLev(SDSHOT handle, Sint8 *drct_lev)
{
    SDE_ERR err = 0;
    Uint8 buf[4];

    if (sd_state == 0) {
        err = SDE_ERR_NO_INIT;
    } else if (handle == 0) {
        err = SDE_ERR_HANDLE_NULL;
    } else if (drct_lev == 0) {
        err = SDE_ERR_PTR_NULL;
    } else {
        FUN_8c0640ec(SD_F_SHOT_REC(handle, 0x20C), buf);
        *drct_lev = (Sint8)(buf[0] - 0x80);
    }
    if (err) sdSysErrTrap((void *)0x8C063034, err);
    return err;
}

/* 8C0630BC: the error of a port (the halfword in the sound memory). The handle and the pointer must not be -1 either */
SDE_ERR sdShotGetErr(SDSHOT handle, Uint32 *err_out)
{
    SDE_ERR err = 0;
    Uint16 w;

    if (sd_state == 0) {
        err = SDE_ERR_NO_INIT;
    } else if (handle == 0) {
        err = SDE_ERR_HANDLE_NULL;
    } else if ((Uint32)handle == 0xFFFFFFFF) {
        err = SDE_ERR_HANDLE_ILLEGAL_VALUE;
    } else if (err_out == 0) {
        err = SDE_ERR_PTR_NULL;
    } else if ((Uint32)err_out == 0xFFFFFFFF) {
        err = SDE_ERR_PTR_ILLEGAL_VALUE;
    } else {
        FUN_8c064128(SD_F_SHOT_REC(handle, 0x202), &w);
        *err_out = w;
    }
    if (err) sdSysErrTrap((void *)0x8C0630BC, err);
    return err;
}

/* 8C063168: the flags of a port: the byte in the sound memory, with bits 2, 4, 3 and 5 set from the port's handle
   (fields +0x44, +0x48, +0x60, +0x5C: each non-zero sets its bit) */
SDE_ERR sdShotGetFlg(SDSHOT handle, Uint32 *flg)
{
    SDE_ERR err = 0;
    Uint8 b;

    if (sd_state == 0) {
        err = SDE_ERR_NO_INIT;
    } else if (handle == 0) {
        err = SDE_ERR_HANDLE_NULL;
    } else if (flg == 0) {
        err = SDE_ERR_PTR_NULL;
    } else {
        FUN_8c0641c0(SD_F_SHOT_REC(handle, 0x200), &b);
        *flg = b;
        if (SD_F_SHOT_HFIELD(handle, 0x44)) *flg |= 0x4;
        else *flg &= ~0x4;
        if (SD_F_SHOT_HFIELD(handle, 0x48)) *flg |= 0x10;
        else *flg &= ~0x10;
        if (SD_F_SHOT_HFIELD(handle, 0x60)) *flg |= 0x8;
        else *flg &= ~0x8;
        if (SD_F_SHOT_HFIELD(handle, 0x5C)) *flg |= 0x20;
        else *flg &= ~0x20;
    }
    if (err) sdSysErrTrap((void *)0x8C063168, err);
    return err;
}

/* 8C063254: the FX input level of a port (the byte in the sound memory, less 0x80) */
SDE_ERR sdShotGetFxInLev(SDSHOT handle, Sint8 *fx_lev)
{
    SDE_ERR err = 0;
    Uint8 buf[4];

    if (sd_state == 0) {
        err = SDE_ERR_NO_INIT;
    } else if (handle == 0) {
        err = SDE_ERR_HANDLE_NULL;
    } else if (fx_lev == 0) {
        err = SDE_ERR_PTR_NULL;
    } else {
        FUN_8c0640ec(SD_F_SHOT_REC(handle, 0x20A), buf);
        *fx_lev = (Sint8)(buf[0] - 0x80);
    }
    if (err) sdSysErrTrap((void *)0x8C063254, err);
    return err;
}

/* 8C0632DC: the pan of a port (the byte in the sound memory, less 0x80) */
SDE_ERR sdShotGetPan(SDSHOT handle, Sint8 *pan)
{
    SDE_ERR err = 0;
    Uint8 buf[4];

    if (sd_state == 0) {
        err = SDE_ERR_NO_INIT;
    } else if (handle == 0) {
        err = SDE_ERR_HANDLE_NULL;
    } else if (pan == 0) {
        err = SDE_ERR_PTR_NULL;
    } else {
        FUN_8c0640ec(SD_F_SHOT_REC(handle, 0x207), buf);
        *pan = (Sint8)(buf[0] - 0x80);
    }
    if (err) sdSysErrTrap((void *)0x8C0632DC, err);
    return err;
}

/* 8C063364: the pitch of a port (the word in the sound memory, less 0x8000) */
SDE_ERR sdShotGetPitch(SDSHOT handle, Sint16 *pitch)
{
    SDE_ERR err = 0;
    Uint32 w;

    if (sd_state == 0) {
        err = SDE_ERR_NO_INIT;
    } else if (handle == 0) {
        err = SDE_ERR_HANDLE_NULL;
    } else if (pitch == 0) {
        err = SDE_ERR_PTR_NULL;
    } else {
        FUN_8c06409c(SD_F_SHOT_REC(handle, 0x210), &w);
        *pitch = (Sint16)(w - 0x8000);
    }
    if (err) sdSysErrTrap((void *)0x8C063364, err);
    return err;
}

/* 8C0634D8: the total sample frames of a port (the word in the sound memory) */
SDE_ERR sdShotGetTotalSmpFrame(SDSHOT handle, Uint32 *cur_smp_frame)
{
    SDE_ERR err = 0;
    Uint32 w;

    if (sd_state == 0) {
        err = SDE_ERR_NO_INIT;
    } else if (handle == 0) {
        err = SDE_ERR_HANDLE_NULL;
    } else {
        FUN_8c064170(SD_F_SHOT_REC(handle, 0x220), &w);
        *cur_smp_frame = w;
    }
    if (err) sdSysErrTrap((void *)0x8C0634D8, err);
    return err;
}

/* 8C063550: the volume of a port (the byte in the sound memory, less 0x80) */
SDE_ERR sdShotGetVol(SDSHOT handle, Sint8 *vol)
{
    SDE_ERR err = 0;
    Uint8 buf[4];

    if (sd_state == 0) {
        err = SDE_ERR_NO_INIT;
    } else if (handle == 0) {
        err = SDE_ERR_HANDLE_NULL;
    } else {
        FUN_8c0640ec(SD_F_SHOT_REC(handle, 0x205), buf);
        *vol = (Sint8)(buf[0] - 0x80);
    }
    if (err) sdSysErrTrap((void *)0x8C063550, err);
    return err;
}
