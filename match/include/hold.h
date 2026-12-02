/* hold.h: the two parts of a holding thing that carry a player's ship each (match/src/hold.c): each part's set-up, draw
   and step, and the draw and step of both, which says whether it has arrived (its progress past 0x7FFF). */
#ifndef HOLD_H
#define HOLD_H

#include "sdk.h"
#include "hold_side.h"

void hold_part_setup(Uint8 k, HoldWork *w);     /* 8C0CD7DC: part k's set-up: its flares, its places and angles, its goal by on */
void hold_part_draw(Uint32 k, HoldWork *w);     /* 8C0CD2CC: part k's draw, with the ship it holds */
void hold_part_step(Uint8 k, HoldWork *w);      /* 8C0CD4A8: part k's step: its place and angles toward the goal by the progress */
void hold_draw(void *work);                     /* 8C0CD488: both parts' draws */
Sint32 hold_arrived(void *work);                /* 8C0CD628: both parts' steps; 1 when the progress is past 0x7FFF */

#endif
