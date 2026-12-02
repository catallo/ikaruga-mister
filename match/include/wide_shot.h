/* wide_shot.h: a wide shot, two boxes that rise and a model at their middle (match/src/wide_shot.c). */
#ifndef WIDE_SHOT_H
#define WIDE_SHOT_H

#include "sdk.h"
#include "collide.h"

/* the record a wide shot is made from (0x40 bytes, the caller's init struct) */
typedef struct WideSrc {
    Sint32 unk_00;
    Float a;                        /* +0x04: the height the shot starts at */
    Sint32 unk_08;
    Sint32 unk_0c;
    Sint32 unk_10;
    Sint32 unk_14;
    Float unk_18[8];                /* +0x18 .. +0x37: 0 */
    Uint8 kind;                     /* +0x38: the kind (0 to 5): the model and whether its boxes are made */
    Uint8 unk_39[7];                /* +0x39 .. +0x3F: 0 */
} WideSrc;

/* the shot's work (0x5C bytes) */
typedef struct WideShot {
    Sint32 model;                   /* +0x00: the model (bank << 16 | model) */
    Uint8 boxes;                    /* +0x04: not 0: its boxes are made and probed */
    Uint8 unk_05[3];
    Float x;                        /* +0x08: 0: the model's place */
    Float y;                        /* +0x0C: its height: a + 40, up by DAT_8c200df4 a frame */
    Float z;                        /* +0x10: 0 */
    Float x1;                       /* +0x14: the first box's x: -12.5 or -26 (kind 4 or not) */
    Float y1;                       /* +0x18: its height (a) */
    Float unk_1c;                   /* +0x1C: 0 */
    Float x2;                       /* +0x20: the second box's x: 12.5 or 26 */
    Float y2;                       /* +0x24: its height (a) */
    Float unk_28;                   /* +0x28: 0 */
    HitBox box1;                    /* +0x2C: the first box (box_init) */
    HitBox box2;                    /* +0x44: the second box */
} WideShot;

void wide_shot_draw(void *work);                        /* 8C0AE900 */
void wide_shot_step(void *work);                        /* 8C0AE970 */
void wide_shot_make(WideSrc *src);                      /* 8C0AE9E4 */
void wide_shot_fire(Sint32 kind, Float a);              /* 8C0AEB48 */

#endif
