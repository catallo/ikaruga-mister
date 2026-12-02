/* sd2_sys.c: the sound library's system routines (Sega's sg_sd2): the error trap and its callback, the soft
   interrupt value of the G2 DMA, the host command buffer's flush and its server, the server of each vertical blank,
   the slot numbers, the library's start and finish, and the fade's calculation. The library's state is sd_state
   (8C12E430); the routines that run with interrupts masked save and restore IMASK (SD2_IMASK_MAX / SD2_IMASK_SET).
   The G2 DMA routines keep their value in the state (no register is touched). */
#include "sd2_sys.h"

/* a routine passes its own address to the trap: written as the game's literal, not as a reference to ours */

/* the library's state beyond sd_state's own fields: the error trap's record (the routine and the code, 8C0DA830 and 34) */
extern Uint32 DAT_8c0da830;
extern Uint32 DAT_8c0da834;
/* the host command the slot numbers go out in (FUN_8c05eb6c queues it): 8C12E9EC */
extern SD2_CMD_SLOTS DAT_8c12e9ec;
/* the library's routines of the other files, by their Ghidra names where they have none yet */
extern void FUN_8c02c504();
extern void FUN_8c02a9b4();
extern void *memset();
extern void sdMemBlkInit();
extern void sdMemBlkQueueInit();
extern void sdHostCmdPrimBufInit();
extern void sdHostCmd2ndBufInit();
extern void sdModuleRefInit();
extern void sdArm7ResetKeep();
extern void sdDrvFinish();
extern SDE_ERR sdSndMemClear();

/* 8C064510: the library's error trap: records the routine and the error (8C0DA830, 8C0DA834), then calls the
   error callback the application set (sd_state +0xC88) with the routine, the error and no message */
void sdSysErrTrap(void *routine, Sint32 err)
{
    SD_ERR_CALLBACK_FUNC cb;

    DAT_8c0da830 = (Uint32)routine;
    DAT_8c0da834 = (Uint32)err;
    if (sd_state == 0 || *(Uint32 *)((Uint8 *)sd_state + 0xC88) == 0) return;
    cb = (SD_ERR_CALLBACK_FUNC)*(Uint32 *)((Uint8 *)sd_state + 0xC88);
    cb(routine, (SDE_ERR)err, 0);
}

/* 8C064548: the library's finish: the sound driver and the ARM7 are stopped (when the driver runs), the sound memory
   cleared, the two tables freed, the state cleared (sd_state to 0, the running flag to 0). NO_INIT without the state */
SDE_ERR sdSysFinish(void)
{
    Uint32 im;
    SDE_ERR err = 0;

    SD2_IMASK_MAX(im);
    if (sd_state == 0) {
        err = SDE_ERR_NO_INIT;
    } else {
        if (DAT_8c12e42c == 1) sdDrvFinish();
        sdArm7ResetKeep();
        sdSndMemClear(0, 0x800000);
        FUN_8c02c504(*(Uint32 *)((Uint8 *)sd_state + 0xC84));
        FUN_8c02a9b4(*(Uint32 *)((Uint8 *)sd_state + 0x68));
        memset(sd_state, 0xFF, 0xC8C);
        sd_state = 0;
        DAT_8c12e42c = 0;
    }
    if (err) sdSysErrTrap((void *)0x8C064548, err);
    SD2_IMASK_SET(im);
    return err;
}

/* 8C06461C: one serving of the host command queue; its error, if any, goes to the trap */
SDE_ERR sdSysHostCmdOnce(void)
{
    SDE_ERR err = sdHostCmdServer();

    if (err) sdSysErrTrap((void *)0x8C06461C, err);
    return err;
}

/* 8C064648: the G2 DMA's soft interrupt value (sd_state +0x70) into *value; NO_INIT, or PTR_NULL for a null pointer */
SDE_ERR sdSysG2DmaGetSoftInterrupt(Uint32 *value)
{
    Uint32 im;
    SDE_ERR err = 0;

    SD2_IMASK_MAX(im);
    if (sd_state == 0) {
        err = SDE_ERR_NO_INIT;
    } else if (value == 0) {
        err = SDE_ERR_PTR_NULL;
    } else {
        *value = *(Uint32 *)((Uint8 *)sd_state + 0x70);
    }
    if (err) sdSysErrTrap((void *)0x8C064648, err);
    SD2_IMASK_SET(im);
    return err;
}

/* 8C0646C0: sets the G2 DMA's soft interrupt value (sd_state +0x70) */
SDE_ERR sdSysG2DmaSetSoftInterrupt(Uint32 value)
{
    Uint32 im;
    SDE_ERR err = 0;

    SD2_IMASK_MAX(im);
    if (sd_state == 0) {
        err = SDE_ERR_NO_INIT;
    } else {
        *(Uint32 *)((Uint8 *)sd_state + 0x70) = value;
    }
    if (err) sdSysErrTrap((void *)0x8C0646C0, err);
    SD2_IMASK_SET(im);
    return err;
}

/* 8C064728: serves the host command queue by mode: 0 once; 1 until it is not busy (0xB000003 is busy); 2 until
   the queue (sd_state +0x18, its count) is empty, each serving until it is not busy. Nothing unless the count is
   0 or more. The mode is the first argument register of each serving, as the game passes it on. */
SDE_ERR sdSysHostCmdBufFlush(const SDE_HOST_CMD_FLUSH_MODE mode)
{
    SDE_ERR err = 0;

    if (*(Sint32 *)((Uint8 *)sd_state + 0x18) >= 0) {
        if (mode == SDE_HOST_CMD_FLUSH_MODE_NORMAL) {
            err = sdHostCmdServer(mode);
        } else if (mode == SDE_HOST_CMD_FLUSH_MODE_FORCE) {
            do {
                err = sdHostCmdServer(mode);
            } while (err == SDE_ERR_DRV_BUSY);
        } else if (mode == SDE_HOST_CMD_FLUSH_MODE_FORCE_ALL) {
            while (*(Sint32 *)((Uint8 *)sd_state + 0x18) > 0) {
                do {
                    err = sdHostCmdServer(mode);
                } while (err == SDE_ERR_DRV_BUSY);
            }
        }
    }
    if (err) sdSysErrTrap((void *)0x8C064728, err);
    return err;
}

/* 8C0647AC: the server of the system, run each vertical blank: the host command queue and the memory blocks, when
   the state is there and the library runs. Always 0 */
SDE_ERR sdSysServer(void)
{
    Uint32 im;

    SD2_IMASK_MAX(im);
    if (sd_state != 0 && DAT_8c12e42c == 1) {
        sdHostCmdServer();
        sdMemBlkServer();
    }
    SD2_IMASK_SET(im);
    return 0;
}

/* 8C06480C: the error callback the application gives (sd_state +0xC88) */
SDE_ERR sdSysSetErrCallback(const SD_ERR_CALLBACK_FUNC callback)
{
    SDE_ERR err = 0;

    if (sd_state == 0) {
        err = SDE_ERR_NO_INIT;
    } else {
        *(void **)((Uint8 *)sd_state + 0xC88) = (void *)callback;
    }
    if (err) sdSysErrTrap((void *)0x8C06480C, err);
    return err;
}

/* 8C06484C: the slot numbers of the MIDI, one-shot and PCM stream ports: each 0 to 0x40 (0x10 for PCM), their sum
   at most 0x40. Sent to the driver as a host command (0x8D), and kept in the state (+0x34, 35, 36) when it is queued.
   NO_INIT unless the library runs; PRM_OVER_RANGE for a bad number */
SDE_ERR sdSysSetSlotNum(const Sint32 midi_slot_num, const Sint32 shot_slot_num, const Sint32 pstm_slot_num)
{
    Sint32 err;

    if (sd_state == 0 || DAT_8c12e42c != 1) {
        err = SDE_ERR_NO_INIT;
    } else if (midi_slot_num < 0 || midi_slot_num > 0x40 || shot_slot_num < 0 || shot_slot_num > 0x40 ||
               pstm_slot_num < 0 || pstm_slot_num > 0x10 || midi_slot_num + shot_slot_num + pstm_slot_num > 0x40) {
        err = SDE_ERR_PRM_OVER_RANGE;
    } else {
        DAT_8c12e9ec.id = 0x8D;
        DAT_8c12e9ec.a = (Sint8)midi_slot_num;
        DAT_8c12e9ec.b = (Sint8)shot_slot_num;
        DAT_8c12e9ec.c = (Sint8)pstm_slot_num;
        err = FUN_8c05eb6c(&DAT_8c12e9ec);
        if (err == 0) {
            *(Sint8 *)((Uint8 *)sd_state + 0x34) = (Sint8)midi_slot_num;
            *(Sint8 *)((Uint8 *)sd_state + 0x35) = (Sint8)shot_slot_num;
            *(Sint8 *)((Uint8 *)sd_state + 0x36) = (Sint8)pstm_slot_num;
        }
    }
    if (err != 0) sdSysErrTrap((void *)0x8C06484C, err);
    return err;
}

/* 8C064918: the vertical blank's server: the system's, then the MIDI, one-shot and PCM stream servers, when the
   library runs; interrupts masked meanwhile */
void sdSysVsyncServer(void)
{
    Uint32 im;

    SD2_IMASK_MAX(im);
    if (sd_state != 0 && DAT_8c12e42c == 1) {
        sdSysServer();
        sdMidiServer();
        sdShotServer();
        sdPstmServer();
    }
    SD2_IMASK_SET(im);
}

/* 8C06498C: the library's start (sdSysInit in the game's order): the state at the 32-byte boundary of 8C1274A3, cleared
   to 0xFF (0xC8C bytes), the memory blocks, the queues and the host command buffers set up, the module references,
   the memory-block transfer mode (CPU), two 64-entry handle tables, the error callback cleared */
SDE_ERR sdSysInit(void)
{
    Uint32 im;
    Uint32 *base;

    SD2_IMASK_MAX(im);
    sd_state = (SdState *)(0x8C1274A3 & ~31u);
    memset(sd_state, 0xFF, 0xC8C);
    *(Uint32 *)((Uint8 *)sd_state + 0xA8) = 0;
    base = (Uint32 *)(0x8C12814E & ~31u);
    sdMemBlkInit(0x8C11F124, 64, 0x8C120324, 0x100);
    sdMemBlkQueueInit(0x8C120124, 64);
    sdHostCmdPrimBufInit(base);
    sdHostCmd2ndBufInit(0x8C128350, 0x200);
    *(Uint32 *)((Uint8 *)sd_state + 0x28) = 0;
    *(Uint32 *)((Uint8 *)sd_state + 0x2C) = 0;
    sdModuleRefInit();
    *(Uint32 *)((Uint8 *)sd_state + 0x24) = 0;
    DAT_8c12e42c = 0;
    sdMemBlkSetTransferMode(SDE_MEMBLK_TRANSFER_MODE_DMA);
    sdMemBlkCreate((SDMEMBLK *)((Uint8 *)sd_state + 0x464));
    sdMemBlkCreate((SDMEMBLK *)((Uint8 *)sd_state + 0x438));
    *(Uint32 *)((Uint8 *)sd_state + 0x460) = 0x800000;
    sdSysSetErrCallback(0);
    SD2_IMASK_SET(im);
    return 0;
}

/* 8C064AA4: the fade's step: (end - start) over time (rounded up to 16 when negative), out; NO_INIT without the state */
SDE_ERR sdUtilCalculationFade(Sint32 start, Sint32 end, Sint32 time, Sint32 *out)
{
    SDE_ERR err = 0;

    if (sd_state == 0) {
        err = SDE_ERR_NO_INIT;
    } else {
        if (time < 0) time += 15;
        *out = (end - start) / (time >> 4);
    }
    if (err) sdSysErrTrap((void *)0x8C064AA4, err);
    return err;
}
