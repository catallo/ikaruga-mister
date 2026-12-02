/* sd_a_arm7.c: the sound driver's ARM7 reset (Sega's sdArm7ResetKeep and sdArm7ResetRel, sg_sd2): the AICA's ARM7 is
   held in reset, or let run, through its control register (0xA0702C00, bit 0). Each reads the register with Sega's word
   copy (FUN_8c02b094) and writes it back with the other (FUN_8c02b450), with every interrupt masked meanwhile; Keep
   sets the bit, Rel clears it. */
#include "sd_a_arm7.h"
#include "sd_memblk.h"
#include "sd_a_imask.h"

/* Sega's word copies to and from the AICA (the game's own helpers): src, dst, the element size, the count and the two
   step modes (0: none, 1: forward, 2: backward), as the game passes them */
Sint32 FUN_8c02b094(void *src, void *dst, Sint32 size, Sint32 count, Sint32 src_mode, Sint32 dst_mode);
Sint32 FUN_8c02b450(void *src, void *dst, Sint32 size, Sint32 count, Sint32 src_mode, Sint32 dst_mode);

/* 8C05D390: the ARM7 held in reset (bit 0 of the control register set); returns 0 */
Sint32 sdArm7ResetKeep(void)
{
    Uint32 old;
    Uint32 v;

    SD_A_IMASK_MAX(old);
    FUN_8c02b094((void *)SD_ARM7_CTRL_REG, &v, 4, 1, 1, 1);
    v = v | 1;
    FUN_8c02b450(&v, (void *)SD_ARM7_CTRL_REG, 4, 1, 1, 1);
    SD_A_IMASK_SET(old);
    return 0;
}

/* 8C05D400: the ARM7 let run (bit 0 cleared); returns 0 */
Sint32 sdArm7ResetRel(void)
{
    Uint32 old;
    Uint32 v;

    v = 0;
    SD_A_IMASK_MAX(old);
    FUN_8c02b094((void *)SD_ARM7_CTRL_REG, &v, 4, 1, 1, 1);
    v = v & 0xFFFFFFFEu;
    FUN_8c02b450(&v, (void *)SD_ARM7_CTRL_REG, 4, 1, 1, 1);
    SD_A_IMASK_SET(old);
    return 0;
}
