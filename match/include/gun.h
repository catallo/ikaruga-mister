/* gun.h: a gun on the ground (match/src/gun.c): it scrolls down with the stage, fires a round of sparks and debris
   at intervals while its hit point at the fire point is outside the areas, and bursts when it is shot down. Made by
   gun_make (task gun_update, draw gun_draw, work 0x84, list 3) from its spec. */
#ifndef GUN_H
#define GUN_H

#include "sdk.h"
#include "collide.h"

/* a gun's work: 0x84 bytes, with its task header before it */
typedef struct Gun {
    Uint8 model;                    /* +0x00: the model draw's result (gun_draw); 0 when drawn */
    Uint8 pad_01[3];
    NJS_POINT3 pos;                 /* +0x04: its place (y drifts down a frame) */
    NJS_POINT3 vel;                 /* +0x10: its debris' velocity: (0, the drift, 0) */
    Uint8 pad_1c[4];
    Sint32 angle;                   /* +0x20: its turn about Y (and its fire point's about Z) */
    Uint8 pad_24[4];
    HitObj hit;                     /* +0x28: its hit object (made by part_make): its team at +0x2A (the side bits),
                                       its hit points at +0x30 (0: shot down) */
    Uint8 state;                    /* +0x68: 0 when it is not firing; 1 once made */
    Uint8 unk_69;                   /* +0x69: 0 when made */
    Uint8 timer;                    /* +0x6A: counts frames while it fires; a round each 16 */
    Uint8 pad_6b;
    NJS_POINT3 fire;                /* +0x6C: the point it fires from (its z is raised by 2.5 when it bursts) */
    NJS_POINT3 hit_pt;              /* +0x78: the point the areas test (area_probe) */
} Gun;

void gun_draw(void *work);                      /* 8C0AFFC8 */
void gun_update(void *work);                    /* 8C0B0068 */
void gun_make(Uint8 *spec);                     /* 8C0B0298 */

#endif
