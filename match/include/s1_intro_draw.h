/* s1_intro_draw.h: the stage 1 opening's task: its creation, draw and end (match/src/s1_intro_draw.c). The task is
   intro_update's (s1_intro.h). */
#ifndef S1_INTRO_DRAW_H
#define S1_INTRO_DRAW_H

#include "sdk.h"

void intro_create(void);                    /* 8C09FEDC: makes the opening's task (list 5, work 0x148) */
void intro_draw(void *work);                /* 8C09FD10 */
void intro_end(void *work);                 /* 8C09FED0 (a label in Ghidra's listing): the task's end, its path freed */

#endif
