/* sd_a_arm7.h: the sound driver's ARM7 reset (sdArm7ResetKeep, sdArm7ResetRel, Sega's sg_sd2): the AICA's ARM7 is
   held in reset (Keep) or let run (Rel). Both go through Sega's word copies to and from the AICA register 0xA0702C00
   (FUN_8c02b094, FUN_8c02b450), as the game does, with the interrupt mask raised meanwhile. */
#ifndef SD_A_ARM7_H
#define SD_A_ARM7_H

#include "sdk.h"

#define SD_ARM7_CTRL_REG  0xA0702C00u   /* the AICA register that holds the ARM7's reset bit (bit 0) */

Sint32 sdArm7ResetKeep(void);
Sint32 sdArm7ResetRel(void);

#endif
