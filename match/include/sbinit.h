/* sbinit.h: the system's set-up and shut-down (match/src/sbinit.c): Sega's sbinit.c as the NAOMI has it */
#ifndef SBINIT_H
#define SBINIT_H

#include "sdk.h"

#define SB_FILES    8               /* files open at once on the disc */
#define SB_BUFFERS  1024            /* entries of the disc's directory buffer */

extern Uint8 gMapleRecvBuf[1024 * 24 * 2 + 32];
extern Uint8 gMapleSendBuf[1024 * 24 * 2 + 32];
extern Uint8 gdfswork[0x1394];      /* GDFS_WORK_SIZE(SB_FILES) + 32 (the header's GDFS_WORK has no size) */
extern Uint8 gdfscurdir[GDFS_DIRREC_SIZE(SB_BUFFERS) + 32];
extern Uint8 sb_int_stack[0x5000];  /* its end is the stack syHwInit and the fibers are given */
extern Uint8 sb_fbr_work[16 * 8];   /* the fiber library's work, 16 fibers */

void sbInitSystem(void);
void sbExitSystem(void);
void sb_constructors(void);
void sb_destructors(void);

#endif
