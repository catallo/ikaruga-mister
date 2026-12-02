/* sd_b_memblk.c: the sound library's memory block routines not in sd_memblk.c (Sega's sg_sd2): destroying a handle, and
   the CPU transfer of a block (the state's last handle and transfer count are kept, and the transfer is run by 8C0618B8
   with the block's buffer, size and the end handler). Both run with interrupts masked, as the rest of the library. */
#include "sd_b_memblk.h"
#include "sd_b_host.h"

/* 8C05EEAC: destroys a handle: it must be a block (sdMemBlkCheck), with its state read (sdMemBlkGetStat); a block in
   use is marked freed and the library's count of blocks in use goes down. 0x7000102 for a handle that is not in use.
   The game also searches the library's table for the handle and waits for a busy one (state 2) to be free; neither
   changes the result: its outcome leads to the same exit, and the wait (8C05EF34 to 8C05EF42) is never
   entered: the register its test reads is zeroed in a delay slot before it, so the test is always true and the branch
   skips the wait. Neither is written. */
Sint32 sdMemBlkDestroy(SdMemBlk *p)
{
    Sint32 err, stat;
    Uint32 old;

    old = get_imask();
    set_imask(15);
    err = sdMemBlkCheck(p);
    if (err == 0) {
        err = sdMemBlkGetStat(p, &stat);
        if (err == 0) {
            if (p->magic == SD_MEMBLK_MAGIC) {
                p->magic = SD_MEMBLK_FREED;
                sd_state->memblk_use--;
            } else {
                err = 0x7000102;
            }
        }
    }
    set_imask(old);
    if (err != 0) sdSysErrTrap(sdMemBlkDestroy, err);
    return err;
}

/* 8C05ED50: transfers a block to the CPU's copy (8C0618B8) at dst: the handle is checked, the library's last handle is
   set to it and its transfer count goes up; the transfer gets the block's buffer (real use), size, and the end handler
   with the handle as its argument. The trap comes before the interrupt mask is put back, as in the game. */
Sint32 sdMemBlkCpuTransfer(SdMemBlk *p, Sint32 dst)
{
    Sint32 err;
    Uint32 old;

    old = get_imask();
    set_imask(15);
    err = sdMemBlkCheck(p);
    if (err == 0) {
        SD_B_PTR(0x6C) = p;
        SD_B_U32(0x60) += 1;
        err = FUN_8c0618b8(p->real_ptr, dst, p->real_sz, sdMemBlkEndTransferHandller, p);
    }
    if (err == 0) {
        set_imask(old);
        return err;
    }
    sdSysErrTrap(sdMemBlkCpuTransfer, err);
    set_imask(old);
    return err;
}
