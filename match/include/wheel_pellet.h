/* wheel_pellet.h: the pellets flung from the boss wheel's arms (match/src/wheel_pellet.c): a bullet with a hit object (HitObj at
   +0x20, as absorb's source), a task on list 4 (work 0x78), made by wheel_pellet_make from a place and a speed. */
#ifndef WHEEL_PELLET_H
#define WHEEL_PELLET_H

#include "sdk.h"
#include "collide.h"
#include "sprite.h"

/* an pellet's work (0x78 bytes, a task on list 4; update wheel_pellet_update, draw wheel_pellet_draw) */
typedef struct WheelPellet {
    NJS_POINT3 pos;                 /* +0x00: its place (x, y, z) */
    Float depth;                    /* +0x0C: its depth; the draw takes it with the flicker (5e-5 a frame) */
    NJS_POINT3 vel;                 /* +0x10: its speed a frame */
    Float margin;                   /* +0x1C: 0 when made; the edge the pellet may go past before it ends */
    HitObj hit;                     /* +0x20: its hit object (its team at +0x22, its flag byte at +0x23, hp at +0x28) */
    Uint8 frame;                    /* +0x60: the sprite's frame, 0 to 3 (up a frame every other count) */
    Uint8 count;                    /* +0x61: counts a frame */
    Angle angle;                    /* +0x64: the angle the pellet was made at (its radius's direction) */
    Sint32 sprite;                  /* +0x68: the sprite set (0x10404), the frame is added to it */
    Uint32 flags;                   /* +0x6C: the draw flags (0 or 2, with 0x800000 and 0x10000 by the team bit) */
    NJS_POINT2 *scale;              /* +0x70: the scale the sprite is drawn at (a constant) */
    void *parent;                   /* +0x74: the object that made it */
} WheelPellet;

Sint32 wheel_pellet_near_ship(Float *pos);                                /* 8C0BEC48 */
void wheel_pellet_draw(void *work);                                       /* 8C0BECC0 */
void wheel_pellet_update(void *work);                                     /* 8C0BEE04 */
void *wheel_pellet_make(void *parent, Sint32 team, Float *pos, Angle ang, Float len); /* 8C0BEF14 (len in fr4) */

#endif
