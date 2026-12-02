/* mode_end.h: the ending (scene 12, match/src/mode_end.c): its bank, its logo, its update task and its end. */
#ifndef MODE_END_H
#define MODE_END_H

#include "sdk.h"

typedef struct EndingWork {     /* the ending's update task's work (ending_update) */
    Uint16 timer;               /* +0x00: frames left in phase 1 (0x834 when phase 1 starts) */
    Uint8 phase;                /* +0x02: 0 to 3: 0 starts, 1 waits for a press or the timer, 2 ends, 3 done */
} EndingWork;

void ending_logo_draw(void);            /* 8C0D1760 */
void ending_update(EndingWork *w);      /* 8C0D1784 */
void ending_end(void);                  /* 8C0D1A5C */

#endif
