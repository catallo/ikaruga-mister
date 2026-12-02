/* six_part_update.h: the update of the six-part model (match/src/six_part_update.c; six_part.h has its make and draw).
   Its work is six_part.h's SixPart, here with the fields the update uses named. */
#ifndef SIX_PART_UPDATE_H
#define SIX_PART_UPDATE_H

#include "sdk.h"

typedef struct SixPartWork {
    Uint8 state;                    /* +0x00: the update's switch (0 to 7) */
    Uint8 pad_01[3];
    Sint32 unk_04;                  /* +0x04: cleared at the end of state 1 */
    Uint8 pad_08;
    Uint8 turn_y;                   /* +0x09: 0: the Y spin speed rises, 1: it falls (state 3) */
    Uint8 turn_z;                   /* +0x0A: the same for Z */
    Uint8 pad_0b;
    Sint32 rot[3];                  /* +0x0C: the body's turns about X, Y, Z */
    Sint32 spin[3];                 /* +0x18: their speeds (state 3) */
    Sint32 rise_speed;              /* +0x24: speed of the angle's rise (state 1), up to 0x20 */
    Sint32 angle;                   /* +0x28: the side parts' turn, rises to 0x1000 (state 1) */
    Float fall;                     /* +0x2C: the side parts' fall speed (state 6), down to -0.35 */
    Float side_x;                   /* +0x30: the side parts' place across */
} SixPartWork;

void six_part_update(void *work);   /* 8C0CCBA0 */

#endif
