/* debris.h: the debris: a piece thrown out by a bullet's end (match/src/debris.c): a task on list 4 of 0x68 bytes that
   flies on by its speed, spins, and ends off the field (a burst of hit effects, or a puff when it is out of life) */
#ifndef DEBRIS_H
#define DEBRIS_H

#include "sdk.h"

/* a piece of debris: its work 0x68 bytes */
typedef struct Debris {
    NJS_POINT3 pos;                 /* +0x00: x, y (z is 0: the draw's z is depth) */
    Float depth;                    /* +0x0C: the sprite's depth (1.0004 unless given) */
    NJS_POINT3 vel;                 /* +0x10: its speed, added to pos each frame */
    Float margin;                   /* +0x1C: 0: the field's bounds are 30 by 40 beyond this */
    Uint8 part[0x40];               /* +0x20: its part (FUN_8c08a394 makes it): +0x22 the kind byte (0xFF), +0x23 the
                                       side byte (0), +0x28 its life (1) */
    Sint32 angle;                   /* +0x60: its spin, up by 0x200 a frame */
    Uint32 flags;                   /* +0x64: the sprite's flags */
} Debris;

void debris_burst(Debris *d);
void debris_draw(void *work);
void debris_update(void *work);
Debris *debris_create(Uint32 flags, NJS_POINT3 *pos, NJS_POINT3 *vel);
void debris_create_at(Float speed, Uint32 flags, NJS_POINT3 *pos, Angle ang);
void obj74_draw(void *work);

#endif
