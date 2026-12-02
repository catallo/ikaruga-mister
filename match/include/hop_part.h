/* hop_part.h: hopping parts (match/src/hop_part.c) */
#ifndef HOP_PART_H
#define HOP_PART_H

#include "sdk.h"

/* the room after an hop part's work (+0x78): its centre, its swing and its climb */
typedef struct HopFx {
    Float x;                        /* +0x00: the centre */
    Float y;                        /* +0x04: the centre: up by DAT_8c200df4 a frame */
    Float z;                        /* +0x08 */
    Float rx;                       /* +0x0C: the swing across: x = rx * cos(angle) + x */
    Float vy;                       /* +0x10: the climb a frame (its speed) */
    Float top;                      /* +0x14: the height at which it starts to slow */
    Float accel;                    /* +0x18: the slowing (-vy / 32) a frame */
    Float h;                        /* +0x1C: the height it has climbed */
    Sint32 angle;                   /* +0x20: the swing's angle, up by 0x200 a frame */
} HopFx;

void hop_place(void *work);                 /* 8C0AF124 */
Sint32 hop_step(void *work);                /* 8C0AF1C0 */
void hop_make(Sint32 *spec);                /* 8C0AF274 */

#endif
