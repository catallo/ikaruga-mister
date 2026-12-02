/* grow_bolt_step.h: the update and draw of a grow bolt (match/src/grow_bolt_step.c). Its work is 0x74 bytes, made by
   8C0CA104 on list 4 with its task header before it. */
#ifndef GROW_BOLT_STEP_H
#define GROW_BOLT_STEP_H

#include "sdk.h"
#include "collide.h"

typedef struct GrowBoltWork {
    Float x, y;                     /* +0x00: its place (the make's pos) */
    Float unk_08;                   /* +0x08: 0 at make */
    Float size;                     /* +0x0C: its size, 1.0002 or 1.0003 (set by the update; the draw's sprite depth) */
    Float vel[3];                   /* +0x10: its speed: x and y are added to its place a frame; z 0 at make */
    Float bound;                    /* +0x1C: 0 at make: the margin of the field's edges (with z) */
    HitObj hit;                     /* +0x20: its hit object (obj_init: the team, hp 1, power 1); hp is +0x28 */
    Uint8 counter;                  /* +0x60: 0 to 7 at make (rand16 & 7): the sprite's frame count */
    Uint8 frame;                    /* +0x61: 0xFF at make; the draw's alpha, down by 15 a frame after its time */
    Uint16 unk_62;                  /* +0x62: 0 at make: the frames it has been */
    Uint16 param6;                  /* +0x64: the make's last argument (the time its alpha holds) */
    Uint16 unk_66;                  /* +0x66: not set (the game leaves it) */
    Sint32 kind;                    /* +0x68: the sprite's kind (the draw's angle) */
    Uint32 flags;                   /* +0x6C: 0x20800000 or 0x20A00000 by the team side bit */
    Uint32 sprite;                  /* +0x70: the sprite's number: 0x11000 plus the counter, set by the update */
} GrowBoltWork;

void grow_bolt_update(void *work);  /* 8C0C9F54 */
void grow_bolt_draw(void *work);    /* 8C0C9EAC */

#endif
