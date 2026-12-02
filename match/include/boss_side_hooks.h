/* boss_side_hooks.h: a boss side's node routines and its end (match/src/boss_side_hooks.c) */
#ifndef BOSS_SIDE_HOOKS_H
#define BOSS_SIDE_HOOKS_H

#include "sdk.h"

void boss_side_before_none(void *arg);  /* 8C0AD374 */
void boss_side_turn_before(Uint8 *w);   /* 8C0AD378 */
void boss_side_end(Uint8 *w);           /* 8C0AD5AC */

#endif
