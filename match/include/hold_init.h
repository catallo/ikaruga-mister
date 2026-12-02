/* hold_init.h: the start of a side of the holding task (match/src/hold_init.c): its place, angles and goal, copied from
   its ship, and the ship hidden. The task's data tables hold2_goal_tab and hold2_goal_rot_tab are defined there too. */
#ifndef HOLD_INIT_H
#define HOLD_INIT_H

#include "sdk.h"
#include "hold_side.h"

extern Float hold2_goal_tab[6];         /* 8C114798: the goal of a side by colour (3 floats each) */
extern Sint32 hold2_goal_rot_tab[6];    /* 8C1147B0: the goal's angles by colour (3 each) */

void hold_side_init(Uint32 k, HoldWork *w);     /* 8C0CF0D8 */

#endif
