/* wisp_part.h: the wisp parts (match/src/wisp_part.c): family B parts (PartB, part.h) that shoot wisps at the ship
   (wisp_aim_a) and move on their velocity. Each kind has a maker (its source record in, the part made with its
   velocity, its step and its count room zeroed) and its step. Their count is the short at +4 of the extra room. */
#ifndef WISP_PART_H
#define WISP_PART_H

#include "sdk.h"
#include "part.h"

Sint32 wisp_fire_step(void *work);
void wisp_fire_make(Sint32 *src);
Sint32 wisp_x_step(void *work);
void wisp_x_make(Sint32 *src);
Sint32 wisp_rise_step(void *work);
void wisp_rise_make(Sint32 *src);
Sint32 wisp_arc_step(void *work);
void wisp_arc_make(Sint32 *src);

#endif
