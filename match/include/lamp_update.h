/* lamp_update.h: a lamp (match/src/lamp_update.c): a shot that flies out from its place at its speed and angle, and
   bursts when it is past 30 units, when the field's edge passes it, when a probe finds it in an area, or when its
   hit points are gone (absorbed). Its task: update lamp_update (8C0B5DAC), draw lamp_draw (8C0B5CD8, lamp.c), work
   0x7C bytes, list 4. lamp_make (8C0B5F10) starts it. */
#ifndef LAMP_UPDATE_H
#define LAMP_UPDATE_H

#include "sdk.h"
#include "collide.h"

/* a lamp's work: 0x7C bytes, with its task header before it */
typedef struct LampWork {
    NJS_POINT3 pos;                 /* +0x00: its place */
    Float depth;                    /* +0x0C: the sprite's depth (1.0005 when made at place z 0) */
    NJS_POINT3 vel;                 /* +0x10: its velocity (polar_point of its speed and angle) */
    Float margin;                   /* +0x1C: added to the field's edges (0 when made) */
    HitObj hit;                     /* +0x20: its hit object (obj_init, team side bit in +0x22, hp at +0x28) */
    Uint8 index;                    /* +0x60: 0 to 3, the sprite's offset; it steps every other frame */
    Uint8 frame;                    /* +0x61: the frames it has run */
    Uint8 unk_62[2];
    Sint32 angle;                   /* +0x64: its angle (the one it was made with) */
    Uint32 sprite;                  /* +0x68: the sprite id (0x10404) */
    Uint32 flags;                   /* +0x6C: the sprite's flags */
    Float *scale;                   /* +0x70: the sprite's scale (DAT_8c0f377c) */
    Float dist;                     /* +0x74: the distance it has flown: its speed is added a frame */
    Float speed;                    /* +0x78: the distance it flies a frame */
} LampWork;

void lamp_update(void *work);                                             /* 8C0B5DAC */
LampWork *lamp_make(Uint32 team, Float *pos, Sint32 angle, Float speed);  /* 8C0B5F10 */

#endif
