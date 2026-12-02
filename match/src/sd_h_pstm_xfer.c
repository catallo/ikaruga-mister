/* sd_h_pstm_xfer.c: the transfer of a wave data block to a PCM stream port's slot (Sega's sg_sd2: sdPstmTransferWaveData),
   and its real use callback (sd_pstm_xfer_real_cb, at 8C062E32, the callback the transfer gives its memory block).
   The transfer's record for the port and slot is in DAT_8c12e524 (0x10 a slot, 0x40 a port). The slot's block is sent
   to the sound memory's bank (the sound memory map of the bank: its address and size, sdSndMemBlockGetMap, capped by the
   mode: 0x7000, 0xF000 or 0x1F000 bytes; the other modes keep the bank's type as the cap) at the slot's position, which
   moves on by the block's real size; the block is sent through sdMemBlkTransfer, and the position wraps to 0 when the
   bank is full (its count goes up by one). The sound memory's first block of a bank (the record's flag at +0xC) is
   cleared through FUN_8c064170 and FUN_8c064254 before. A block that does not fit is PRM_OVER_RANGE. */
#include "sd_h_pstm.h"
#ifndef __MWERKS__
Sint32 sd_pstm_xfer_real_cb(void *rec);   /* below: named natively in sdPstm's transfer */
#endif

/* 8C062C70: a wave data block of memblk to the port's slot. NO_INIT without the library's state, HANDLE_NULL for a null
   handle or memory block, PRM_OVER_RANGE for a slot the port does not have, or a block that does not fit the bank. The
   error goes to the trap */
SDE_ERR sdPstmTransferWaveData(SDPSTM handle, const Sint8 target_slot, SDMEMBLK memblk)
{
    SDE_ERR err = 0;
    Uint8 *rec, *ent;
    Sint32 port, size, ptr, sz, cap, pos, val;
    Uint32 real_sz;

    if (sd_state == 0) {
        err = SDE_ERR_NO_INIT;
    } else if (handle == 0 || memblk == 0) {
        err = SDE_ERR_HANDLE_NULL;
    } else {
        port = *(Sint8 *)handle;
        rec = SD_H_PSTM_REC(port);
        ent = DAT_8c12e524 + port * 0x40 + (Sint32)target_slot * 0x10;
        SD_H_I32(ent, 0) = 1;
        *(SDMEMBLK *)(ent + 8) = memblk;
#ifdef __MWERKS__
        sdMemBlkSetRealUseCallback(memblk, (void *)0x8C062E32, ent);     /* the game's value (the test compares it) */
#else
        sdMemBlkSetRealUseCallback(memblk, (void *)sd_pstm_xfer_real_cb, ent);   /* natively, by name */
#endif
        sdMemBlkGetRealUseSz(memblk, &real_sz);
        size = (Sint32)real_sz;
        pos = SD_H_I32(rec, 0x238 + (Sint32)target_slot * 4);
        if (target_slot < SD_H_S8(rec, 9)) {
            /* a mode other than 0 to 2 (sdPstmPlay keeps such a mode and refuses it) leaves the cap to the register the map
               routine returns in r4: an address, below zero as a signed word, so nothing fits. -1 gives the same result */
            cap = -1;
            sdSndMemBlockGetMap(SDE_DATA_TYPE_PSTM_RING_BUF, SD_H_S8(rec, 0x218 + target_slot), &ptr, &sz);
            if (SD_H_I32(rec, 0x220) == 2) {
                cap = 0x7000;
            } else if (SD_H_I32(rec, 0x220) == 0) {
                cap = 0xF000;
            } else if (SD_H_I32(rec, 0x220) == 1) {
                cap = 0x1F000;
            }
            if (cap < sz) sz = cap;
            if (pos + size <= sz) {
                if (SD_H_I32(ent, 0xC) == 1) {
                    FUN_8c064170(ptr, &val);
                    FUN_8c064254(ptr + sz, val);
                    SD_H_I32(ent, 0xC) = 0;
                }
                if (SD_H_I32(rec, 0x238 + (Sint32)target_slot * 4) == 0) SD_H_I32(ent, 0xC) = 1;
                sdMemBlkTransfer(memblk, ptr + pos);
                SD_H_I32(rec, 0x238 + (Sint32)target_slot * 4) += size;
                if (SD_H_I32(rec, 0x238 + (Sint32)target_slot * 4) == sz) {
                    SD_H_I32(rec, 0x238 + (Sint32)target_slot * 4) = 0;
                    SD_H_I32(rec, 0x248 + (Sint32)target_slot * 4) += 1;
                }
            } else {
                err = SDE_ERR_PRM_OVER_RANGE;
            }
        } else {
            err = SDE_ERR_PRM_OVER_RANGE;
        }
    }
    if (err) sdSysErrTrap((void *)0x8C062C70, err);
    return err;
}

/* 8C062E32: the real use callback of a transfer: its record (the memory block at +8) gets the memory block's user set callback and
   argument as its real use callback and argument, and that callback is run (sd_memblk_exec_real_trap); its result */
Sint32 sd_pstm_xfer_real_cb(void *rec)
{
    void *cb, *arg;
    SDMEMBLK memblk = *(SDMEMBLK *)((Uint8 *)rec + 8);

    sdMemBlkGetUserSetCallback(memblk, &cb, &arg);
    sdMemBlkSetRealUseCallback(memblk, cb, arg);
    return sd_memblk_exec_real_trap(memblk);
}
