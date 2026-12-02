/* boss2_near_task.h: the second boss's near pieces that fall (match/src/boss2_near_task.c): a Boss2Near (boss2_near.h)
   made by boss2_near_make (task boss2_near_update, draw boss2_near_draw, work 0xd4 + extra, list 1), or by
   boss2_near_spawn with its fall set (boss2_near_init, step boss2_near_fall). */
#ifndef BOSS2_NEAR_TASK_H
#define BOSS2_NEAR_TASK_H

#include "sdk.h"
#include "boss2_near.h"

Sint32 boss2_near_fall(void *work);                         /* 8C0AB1A8 (the step: no label of its own in Ghidra) */
void boss2_near_init(Boss2Near *w, Sint32 *spec);           /* 8C0AB1D4 */
void boss2_near_update(void *work);                         /* 8C0AB034 */
Boss2Near *boss2_near_make(Sint32 *spec, Uint32 extra);     /* 8C0AB0FC */
Boss2Near *boss2_near_spawn(Sint32 *spec);                  /* 8C0AB200 */

#endif
