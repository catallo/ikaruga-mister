/* stage_timer.h: a stage's timer (match/src/stage_timer.c): a task whose count of frames, when it runs out, ends it and
   takes one from the stage's count (stage_state_q +0x26). */
#ifndef STAGE_TIMER_H
#define STAGE_TIMER_H

#include "sdk.h"

void timer_update(void *work);          /* 8C0CD190 */
void timer_make(Uint32 frames);         /* 8C0CD1B8 */

#endif
