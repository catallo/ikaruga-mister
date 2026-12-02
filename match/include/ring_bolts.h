/* ring_bolts.h: a ring of bolts that turns (match/src/ring_bolts.c): its work (0xA0 bytes, its task's update) fires a
   ring of bolts every four frames until frame 1141, the ring turning a step a frame. */
#ifndef RING_BOLTS_H
#define RING_BOLTS_H

#include "sdk.h"

/* a ring of bolts's work (0xA0 bytes): the place of the ring's centre, the turn, the bolts' speed terms */
typedef struct RingBolts {
    Uint8 unk_00[0x64];
    Uint16 frames;                  /* +0x64: the frames run (up by 1 each frame) */
    Uint16 unk_66;
    Float x, y;                     /* +0x68: the ring's centre (the work's place, set by its maker) */
    Uint8 unk_70[0x16];
    Uint8 state;                    /* +0x86: 0 at the start (set up: 1), 1 running, others: done */
    Uint8 unk_87;
    Sint32 angle;                   /* +0x88: the angle of the first bolt (0x1000 or -0x1000 at the start), up by spin */
    Sint32 spin;                    /* +0x8C: the turn a fire (the start's angle divided by the count) */
    Uint16 phase;                   /* +0x90: 0 to 3, up by 1 each fire; its speed term is phase * mul * 2 + add */
    Uint16 unk_92;
    Float mul;                      /* +0x94: 0.025 at the start, down by 0.0005 each time the phase comes to 0 */
    Float add;                      /* +0x98: 0.425 at the start, up by 0.005 to 0.575 each time the phase comes to 0 */
    Sint32 count;                   /* +0x9C: the bolts a fire makes (8 at the start) */
} RingBolts;

void ring_bolts_update(RingBolts *r);

#endif
