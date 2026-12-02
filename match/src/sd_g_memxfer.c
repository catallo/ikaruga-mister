/* sd_g_memxfer.c: a block of G2 memory copied into the sound memory (the AICA's RAM at 0xA0800000 plus an offset) as a
   DMA start (Sega's library routine has no name in the SDK's list: its Ghidra name is kept): the result of the start goes to
   sd_dma_status, and the callback (when given, and not -1) is called with its argument. */
#include "sd_g_pstm.h"

/* 8C0618B8: the copy of size bytes from src to the sound memory at off (both checked: off in 0..0x800000, size in 0..
   0x800000 and a multiple of 4, src a multiple of 4). Otherwise 0x3000001, which goes to the trap. The DMA is one word
   of 4 bytes, size/4 times (FUN_8c02b450, the copy routine) */
Sint32 FUN_8c0618b8(Uint32 src, Sint32 off, Sint32 size, void (*cb)(void *), void *arg)
{
    Sint32 err = 0;

    if (off < 0 || off > 0x800000 || size < 0 || size > 0x800000 || (src & 3) != 0 || (size & 3) != 0) {
        err = 0x3000001;
    } else {
        if (size < 0) size += 3;
        sd_dma_status = FUN_8c02b450((void *)src, (Uint8 *)0xA0800000 + off, 4, size >> 2, 1, 1);
        if (cb != 0 && cb != (void (*)(void *))-1) cb(arg);
    }
    if (err) sdSysErrTrap((void *)0x8C0618B8, err);
    return err;
}
