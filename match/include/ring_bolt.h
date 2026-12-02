/* ring_bolt.h: a bolt of a ring (match/src/ring_bolt.c): its task's work (0x88 bytes, list 4, its task header before it).
   Made with a length (its speed), a top speed and a speed up, it turns to aim at the ships, speeds up to its top and goes
   on by its velocity; it ends when hit, absorbed, out of view or when the stage stops the bolts. */
#ifndef RING_BOLT_H
#define RING_BOLT_H

#include "sdk.h"
#include "collide.h"

typedef struct RingBolt {
    Float x, y, z;                  /* +0x00: its place (z: its depth less the camera's distance when drawn) */
    Float depth;                    /* +0x0C: its sprite's depth (1.0005 at make), flickering by 5e-5 a frame */
    Float vel[3];                   /* +0x10: its motion in the frame (polar_point of its length and angle; z 0) */
    Float margin;                   /* +0x1C: how far past the view it may go before it ends (0 at make) */
    HitObj hit;                     /* +0x20: its hit object (team the kind; hp 1; power 1) */
    Float size[2];                  /* +0x60: its first sprite's size (x, y): both grow 0.0125 a frame to 0.6 */
    Float spot;                     /* +0x68: its second sprite's size (both): up 0.05 a frame to 0.75 */
    Uint8 state;                    /* +0x6C: 0 slows and grows, 1 aims and shrinks its size, 2 speeds up to top */
    Uint8 pad_6d[3];
    Sint32 angle;                   /* +0x70: its direction (aim_angle in state 1) */
    Float length;                   /* +0x74: its speed (polar_point's length) */
    Float top;                      /* +0x78: its top speed */
    Float step;                     /* +0x7C: its speed up a frame in state 2 */
    Sint32 flags;                   /* +0x80: its first sprite's flags (0x800000, and 0x10000 when its team is even) */
    Sint32 sprite;                  /* +0x84: its second sprite's flags (bank 0x18 with 4 or 7 by team) */
} RingBolt;

RingBolt *ring_bolt_make(Float length, Float top, Float step, Uint32 kind, Float *place, Sint32 angle); /* 8C0CC7A0 */
void ring_bolt_update(void *work);  /* 8C0CC5C4 */
void ring_bolt_draw(void *work);    /* 8C0CC480 */

#endif
