/* tumbler.h: a tumbling enemy (match/src/tumbler.c): a task on list 3 (work 0x94) with a hit object, that flies on a
   curve from one place to another while it turns and grows; it blows up (explode_at and debris) when its hit points
   are gone, when the stage's flags say so, or when its life runs out. */
#ifndef TUMBLER_H
#define TUMBLER_H

#include "sdk.h"
#include "collide.h"

/* a tumbler's work: 0x94 bytes, after the task header (tumbler_create) */
typedef struct Tumbler {
    Uint16 life;                    /* +0x00: the frames left (the create's last argument); counted down a frame */
    Uint8 unk_02[2];                /* +0x02: not used */
    NJS_POINT3 pos;                 /* +0x04: where it is (drawn at its place, its x, y and z) */
    Sint32 rot[3];                  /* +0x10: its turns about X, Y, Z (the spin and the tumble) */
    HitObj hit;                     /* +0x1C: its hit object (made by obj_make): team 0x35 (side 0) or 0x36, hp 20,
                                       power 1; team bit 0 picks the bank of its sprites (0x87 when set) */
    NJS_POINT3 from;                /* +0x5C: the place it starts from (the create's first argument) */
    NJS_POINT3 to;                  /* +0x68: the place it flies to (the create's second argument; its y goes down 0.05 a frame) */
    Sint32 angle;                   /* +0x74: the flight's angle: 0 to 0x4000, up by step a frame */
    Sint32 step;                    /* +0x78: the create's third argument: the angle up each frame */
    Uint8 fade_a;                   /* +0x7C: the colour of the first flash (up 2 a frame once life is under 60) */
    Uint8 fade_b;                   /* +0x7D: the colour of the second flash (up 6 a frame once life is under 30) */
    Uint8 unk_7e[2];                /* +0x7E: not used */
    Float size_a;                   /* +0x80: the first flash's size (0.5 when made, up 0.025 a frame under 60) */
    Sint32 spin;                    /* +0x84: the angle of the first flash (rand16 every fourth frame under 60) */
    Float size_b;                   /* +0x88: the second flash's size (2.0 when made, down 0.06 a frame under 30) */
    NJS_POINT2 scale;               /* +0x8C: the sprite's scale (0 when made, up 0.025 a frame to 1.25, then 1.0) */
} Tumbler;

void tumbler_update(void *work);
void tumbler_draw(void *work);
Tumbler *tumbler_create(NJS_POINT3 *from, NJS_POINT3 *to, Sint32 step, Uint8 side, Uint16 life);

#endif
