/* homer.h: the homing shots (match/src/homer.c): a shot (task on list 4, work 0xAC; its update is 8C0922C4 and its
   draw 8C092114, outside this file) flies at a velocity, its sprite flickering, a spark trail from time to time and,
   when it has a target, bent toward it; homer_create makes one. */
#ifndef HOMER_H
#define HOMER_H

#include "sdk.h"
#include "collide.h"

/* a homing shot's work: 0xAC bytes after the task header */
typedef struct Homer {
    Float x, y;                     /* +0x00: its place */
    Float unk_08;                   /* +0x08: 0 when made */
    Float size;                     /* +0x0C: the create's place z, or 1.0003 when that is 0 */
    Float vel[3];                   /* +0x10: its velocity (polar_point of the speed and angle) */
    Float bound;                    /* +0x1C: 0 when made: the margin added to the field's edges */
    HitObj hit;                     /* +0x20: its hit object (obj_init) */
    Uint8 trail;                    /* +0x60: 0 when made */
    Uint8 trail_on;                 /* +0x61: 0 when flag bit 3 is set, else 1 */
    Uint8 trail_max;                /* +0x62: 3 when flag bit 4 is set, else 1 */
    Uint8 flick_mask;               /* +0x63: 7 (flag bit 1) or 15: the flicker's range */
    Sint32 angle;                   /* +0x64: its angle (the create's) or, with a target, toward it */
    Sint32 flick_base;              /* +0x68: 0x11000 */
    Sint32 flick;                   /* +0x6C: the sprite id: flick_base + (rand16 & flick_mask) */
    Uint32 flags;                   /* +0x70: the sprite's colour flags */
    Float base;                     /* +0x74: the create's size (its second float argument) */
    Float spin;                     /* +0x78: base * (1 + rand_f / 8) */
    Float reach;                    /* +0x7C: base, or with a target a fifth of its distance */
    Uint8 unk_80;                   /* +0x80: 0 when made */
    Uint8 unk_81[3];
    Uint32 trail_col;               /* +0x84: the trail's flags */
    Uint8 unk_88[0x18];
    Sint32 owner;                   /* +0xA0: the create's first integer argument */
    Float *target;                  /* +0xA4: the thing it homes on (a place), or 0 */
    Sint32 unk_a8;                  /* +0xA8: 0 when made */
} Homer;

Homer *homer_create(Float speed, Float base, Sint32 owner, Uint8 flags, Uint32 team, NJS_POINT3 *pos, Sint32 ang,
                    Float *target);

#endif
