/* ship_pair_rise.h: the ship pair's start, in two parts. ship_pair_make.c (8C0B72B0, 8C0B797C) makes the pair's task:
   the opening (its update FUN_8c0b6d64, match/src/ship_pair.c) or the rise (its update ship_pair_rise, 8C0B768C), each
   a task on list 2 with the ShipPair work (ship_pair.h), its draw wing_alt_draw (8C0B622C). ship_pair_rise.c (8C0B768C,
   8C0B73F0, 8C0B75A4) is the rise: the ships fly up from their places, then go back to the pair's places and end. */
#ifndef SHIP_PAIR_RISE_H
#define SHIP_PAIR_RISE_H

#include "sdk.h"
#include "ship_pair.h"

extern Uint8 play_mode;                 /* 8C174E4C: the players in play (bits 0 and 1); 3 when the scores decide the side */
extern Uint8 play_players_q;            /* 8C174E50: set to 3 by the pair's start, 0 when the rise ends */

void ship_pair_create(void);                        /* 8C0B72B0: the opening's task (update FUN_8c0b6d64) */
void ship_pair_rise_create(void);                   /* 8C0B797C: the rise's task (update ship_pair_rise) */
void ship_pair_rise(void *work);                    /* 8C0B768C: the rise's update: states 0 to 4, then the task ends */
void ship_pair_rise_start(Uint32 i, ShipPair *w);   /* 8C0B73F0: ship i (when on): starts from the ship; rises */
void ship_pair_rise_goal(Uint32 i, ShipPair *w);    /* 8C0B75A4: ship i (when on): starts from its place; goal (+-10, -12.5, 0) */

#endif
