/* turn_task.h: the turning task (match/src/turn_task.c): its work is one float, its angle. */
#ifndef TURN_TASK_H
#define TURN_TASK_H

#include "sdk.h"

void turn_task_update(void *work);
void turn_task_draw(void *work);
void turn_task_make(void);
void turn_task_make_jump(void);

#endif
