/* area_box.h: a box that moves up and is probed by the areas (match/src/area_box.c) until the stage ends. */
#ifndef AREA_BOX_H
#define AREA_BOX_H

#include "sdk.h"
#include "collide.h"

/* the record a box is made from (the caller's 0x40-byte init struct): its height at +4, its kind at +0x38 */
typedef struct AreaBoxSrc {
    Sint32 unk_00;
    Float y;                        /* +0x04: the height the box starts at */
    Uint8 unk_08[0x30];
    Uint8 kind;                     /* +0x38: the box's shape (0 to 5) */
} AreaBoxSrc;

/* the box's work (0x24 bytes) */
typedef struct AreaBox {
    Float x;                        /* +0x00: 0: the probe's x */
    Float y;                        /* +0x04: its height: up by DAT_8c200df4 a frame */
    Sint32 unk_08;                  /* +0x08: 0 */
    HitBox box;                     /* +0x0C: its area (box_init, the kind's points); maxy (+0x1C) is its limit */
} AreaBox;

void area_box_step(void *work);                 /* 8C0AE7AC */
void area_box_make(AreaBoxSrc *src);            /* 8C0AE824 */

#endif
