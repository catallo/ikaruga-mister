/* lamp.h: a lamp (match/src/lamp.c): a sprite at its place, its depth flickering by 5e-5 a frame, drawn with its hit
   object (side 4). Its task (update 8C0B5DAC, not in this file; draw lamp_draw; work 0x7C; list 4). */
#ifndef LAMP_H
#define LAMP_H

#include "sdk.h"
#include "collide.h"

/* a lamp's work: 0x7C bytes, with its task header before it */
typedef struct Lamp {
    NJS_POINT3 pos;                 /* +0x00: its place (z less the camera's distance when drawn) */
    Float depth;                    /* +0x0C: the sprite's depth (sprite_draw_here_z), flickering by 5e-5 each frame */
    Uint8 pad_10[0x10];
    HitObj hit;                     /* +0x20: its hit object; its team's bit 0 (+0x22) sets the flicker's sign */
    Uint8 index;                    /* +0x60: added to the sprite id */
    Uint8 pad_61[3];
    Sint32 angle;                   /* +0x64: the sprite's angle */
    Sint32 sprite;                  /* +0x68: the sprite id (its set and sprite, before the index is added) */
    Uint32 flags;                   /* +0x6C: the sprite's flags */
    NJS_POINT2 *scale;              /* +0x70: the sprite's scale */
    Uint8 pad_74[8];
} Lamp;

void lamp_draw(void *work);                     /* 8C0B5CD8 */

#endif
