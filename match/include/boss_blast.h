/* boss_blast.h: a boss's death blast (match/src/boss_blast.c): a task on list 4 (work 0x7C) that builds up for 180
   frames (spinning sprites, a red and a white flash), then bursts with sparks, and at its end tells the stage one
   event less (players_dec_26). Its draw is 8C08E840 (another file's). */
#ifndef BOSS_BLAST_H
#define BOSS_BLAST_H

#include "sdk.h"

/* the blast's work is ring_fx.h's RingTask (0x7C bytes, after the task header) */

void boss_blast_update(void *work);
void boss_blast_create(void *owner, Float (*matrix)[16], Float scale);

#endif
