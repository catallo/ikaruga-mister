/* sd_a_imask.h: the interrupt mask as Sega's library sets it: the SH's SR bits 4 to 7 (IMASK) are saved in a Uint32 and
   set to 15 (every interrupt masked) at the start of a routine, and put back at its end. The other bits of SR (T, S)
   are kept, as the game's own sequence keeps them (the same macros as sd2_sys.h's SD2_IMASK_MAX / SD2_IMASK_SET, which
   that header cannot be included for: its sg_sd.h declarations clash with sd_memblk.h's). The macros are the game's
   compiler's inline asm; the host build has no SR. */
#ifndef SD_A_IMASK_H
#define SD_A_IMASK_H

#include "sdk.h"

#ifdef __MWERKS__
#define SD_A_IMASK_MAX(im)  { register Uint32 sr_ = 0; asm { STC SR, sr_ }; (im) = (sr_ >> 4) & 0x0F; \
                              sr_ = (sr_ & 0xFFFFFF0F) | (0x0F << 4); asm { LDC sr_, SR }; }
#define SD_A_IMASK_SET(im)  { register Uint32 sr_ = 0; asm { STC SR, sr_ }; \
                              sr_ = (sr_ & 0xFFFFFF0F) | (((im) & 0x0F) << 4); asm { LDC sr_, SR }; }
#else
#define SD_A_IMASK_MAX(im)  ((im) = 0)
#define SD_A_IMASK_SET(im)  ((void)(im))
#endif

#endif
