/* sway_grid.h: a grid of swaying parts (match/src/sway_grid.c) */
#ifndef SWAY_GRID_H
#define SWAY_GRID_H

#include "sdk.h"

/* the room after a sway part's work (+0x78): the centre, the radii, the lift and the sway's angle */
typedef struct SwayFx {
    Float x;                        /* +0x00: the centre */
    Float y;                        /* +0x04: the centre: up by DAT_8c200df4 a frame */
    Float z;                        /* +0x08: the part's z: the lift, shrinking to 0 */
    Float rx;                       /* +0x0C: the radius across */
    Float ry;                       /* +0x10: the radius up */
    Float lift;                     /* +0x14: the z it lifts from (its z when the lift starts) */
    Float gate;                     /* +0x18: the height (y) at which the lift starts */
    Sint32 lift_angle;              /* +0x1C: the lift's angle, up by 0x80 a frame; 0x4000 ends it */
    Sint32 phase;                   /* +0x20: the sway's angle, up by 0x200 a frame */
} SwayFx;

void sway_place(void *work);                /* 8C0AEEEC */
Sint32 sway_step(void *work);               /* 8C0AEF80 */
void sway_grid_make(Sint32 *spec);          /* 8C0AF05C */

#endif
