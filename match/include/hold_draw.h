/* hold_draw.h: the draw of the holding thing's two sides in the second holding task (work 0x290, made at 8C0CF994's
   update; match/src/hold_draw.c). Each side's ship is drawn at the place of its matrix, with two glows at its sides;
   the work's bytes past HoldWork's +0x152 are this task's own (the glows' matrices at +0x178 and +0x1B8, by side). */
#ifndef HOLD_DRAW_H
#define HOLD_DRAW_H

#include "sdk.h"
#include "hold_side.h"

/* a float of the work at a byte offset (the work's fields past HoldWork's +0x152: the glow's scale at +0x158 and +0x164,
   the glow's angles at +0x168 by side and glow) */
#define HOLD_F(w, off) (*(Float *)((Uint8 *)(w) + (off)))

void hold_glow(Uint32 k, Uint32 j, HoldWork *w);        /* 8C0CF2C4: side k's glow j (0 and 1): a sprite at its size, and a second one when +0x164 is set */
void hold_side_draw(Sint32 k, HoldWork *w);             /* 8C0CF3E4: side k's ship and its two glows, in the stage's view */
void hold_sides_draw(void *work);                       /* 8C0CF5AC: the task's draw: both sides */

#endif
