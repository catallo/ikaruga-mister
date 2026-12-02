/* fade_task.h: the fade task and the fog task (match/src/fade_task.c): a fade is a task on list 5 whose work is
   Ninja's fade level (it rises to 1 and ends); the fog task sets the fog's far range to -10000 */
#ifndef FADE_TASK_H
#define FADE_TASK_H

#include "sdk.h"

void fade_task_update(void *work);
void fade_task_start(void);
void fog_task_update(void *work);
void fog_task_start(void);

#endif
