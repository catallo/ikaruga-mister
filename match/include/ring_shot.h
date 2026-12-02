/* ring_shot.h: the shots of a ring of eleven (match/src/ring_shot.c): each is a family B part on a circle about a centre,
   its radius growing a frame, its angle turning, and it is out of the hit list for its first sixteen frames. */
#ifndef RING_SHOT_H
#define RING_SHOT_H

#include "sdk.h"
#include "part.h"

/* a shot's room (0x18 bytes, PartB's extra at +0x78): the circle it turns on */
typedef struct RingShot {
    Float centre[3];                /* +0x00: the centre of the circle (the part's place at make) */
    Float radius;                   /* +0x0C: its radius (6.25 at make, up by 0.1625 a frame) */
    Sint32 angle;                   /* +0x10: its angle round the circle (0x10000 a turn, up by 0x180 a frame) */
    Sint16 timer;                   /* +0x14: its frame count (0 at make) */
} RingShot;

PartB *ring_shot_make(Sint32 *centre, Sint32 angle);
Sint32 ring_shot_step(void *work);
void ring_shot_place(PartB *b);

#endif
