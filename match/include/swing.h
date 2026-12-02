/* swing.h: a swing (match/src/swing.c): a place that goes up and down by 6.75 a frame between 11.5 and -11.5 */
#ifndef SWING_H
#define SWING_H

#include "sdk.h"

typedef struct Swing {
    Uint8 unk_00[4];
    Float y;                        /* +0x04: its height: down (dir 0) or up (dir 1) by 6.75 a frame */
    Uint8 unk_08[0x0C];
    Uint8 dir;                      /* +0x14: 0 while it goes down, 1 while it goes up: flips at each end */
    Uint8 unk_15;
    Uint8 turned;                   /* +0x16: cleared each time it turns */
} Swing;

void swing_step(Swing *s);                      /* 8C0B1058 */

#endif
