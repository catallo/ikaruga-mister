/* ring_fall.h: a falling ring of six parts (match/src/ring_fall.c) */
#ifndef RING_FALL_H
#define RING_FALL_H

#include "sdk.h"

/* the room after a ring part's work (+0x78): the ring's centre, its angle and its wobble */
typedef struct RingFx {
    Float x;                        /* +0x00: the centre (the record's place) */
    Float y;                        /* +0x04: the centre: down by DAT_8c200df4 a frame */
    Float z;                        /* +0x08 */
    Sint32 angle;                   /* +0x0C: the angle round the centre, up by 0x1C0 a frame */
    Sint32 wobble;                  /* +0x10: the wobble's angle, up by 0x80 a frame (the width is 7.5 * |cos|) */
} RingFx;

void ring_place(void *work);                /* 8C0AEC7C */
Sint32 ring_step(void *work);               /* 8C0AED1C */
void ring_make(Sint32 *src);                /* 8C0AEDC0 */

#endif
