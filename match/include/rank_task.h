/* rank_task.h: the ranking's task and the name entry's input (match/src/rank_task.c): the task that shows the
   ranking after a game (and the name the player types), its start and the end of a stage's game for a player. NOTES.md,
   "The game's top level". */
#ifndef RANK_TASK_H
#define RANK_TASK_H

#include "sdk.h"
#include "rank.h"

void name_input(NameWork *w);                   /* 8C084FCC: each frame of the name entry (rank.h) */
void rank_task(NameWork *w);                    /* 8C0850C4: the ranking's task: the name, then the ranking, then ends */
void rank_start(Uint32 pl);                     /* 8C08559C: the ranking task starts for player pl */
void stage_rank_end(Uint32 pl);                 /* 8C0855EC: a player's game ended in the stage: score, ranking or continue */

#endif
