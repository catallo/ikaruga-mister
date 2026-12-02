/* six_part.h: a model of six parts (match/src/six_part.c): a body and five parts about it, turned by its three angles,
   made by six_part_make and drawn by six_part_draw. Its work is 0x34 bytes, its task header before it. */
#ifndef SIX_PART_H
#define SIX_PART_H

#include "sdk.h"

typedef struct SixPart {
    Uint8 unk_00;                   /* +0x00: 0 at make */
    Uint8 pad_01[7];
    Uint8 unk_08[3];                /* +0x08..+0x0A: 0 at make */
    Uint8 pad_0b;
    Sint32 rot_x;                   /* +0x0C: the body's turn about X (0 at make) */
    Sint32 rot_y;                   /* +0x10: the body's turn about Y */
    Sint32 rot_z;                   /* +0x14: the body's turn about Z */
    Sint32 unk_18;                  /* +0x18: 0 at make */
    Sint32 unk_1c;                  /* +0x1C: 0 at make */
    Sint32 unk_20;                  /* +0x20: 0 at make */
    Sint32 unk_24;                  /* +0x24: 0 at make */
    Sint32 angle;                   /* +0x28: the turn of the two side parts, one each way (0 at make) */
    Float unk_2c;                   /* +0x2C: 0 at make */
    Float side_x;                   /* +0x30: the side parts' place (x), one each way (0 at make) */
} SixPart;

void six_part_make(void);           /* 8C0CCF94 */
void six_part_draw(void *work);     /* 8C0CCA10 */

#endif
