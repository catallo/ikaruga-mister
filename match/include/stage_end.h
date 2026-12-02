/* stage_end.h: the stage's end marker (match/src/stage_end.c): a task on list 0 with a 4-byte work, a word set by
   stage_end_set, drawn as model 4:0 with that word as its flags, and ended once the stage is past 2700. */
#ifndef STAGE_END_H
#define STAGE_END_H

#include "sdk.h"

extern Uint32 *stage_end_word;      /* 8C200DF0: the marker's work (its one word), made by stage_end_create */

void stage_end_update(void *work);
void stage_end_draw(void *work);
void stage_end_set(Uint32 flags);
void stage_end_create(void);

#endif
