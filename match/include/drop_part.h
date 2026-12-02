/* drop_part.h: a falling drop, a family C part (match/src/drop_part.c). Its extra (+0x74) is a DropFx: the drop waits,
   then falls at a speed that grows to its top speed, and bounces off the area (a burst of sparks) when it reaches one. */
#ifndef DROP_PART_H
#define DROP_PART_H

#include "sdk.h"
#include "part.h"

typedef struct DropFx {
    Uint16 count;                   /* +0x00: the frames of the state so far */
    Uint16 hold;                    /* +0x02: the frames the drop holds still (state 1) */
    Float max;                      /* +0x04: the top fall speed (a negative number) */
    Float accel;                    /* +0x08: the speed it gains down a frame, until the top */
} DropFx;

Sint32 drop_step(void *work);                                   /* 8C0ADCCC */
PartC *drop_make(Sint32 *src, Float max, Float accel, Sint16 hold);   /* 8C0ADDEC */
PartC *drop_fall(Sint32 *src);                                  /* 8C0ADE54 */

#endif
