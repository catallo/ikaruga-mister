/* orbit_ring.h: the orbiting ring (match/src/orbit_ring.c): a task (list 4, work 0x40) that goes from its start to its
   end, and twelve spoke objects that turn round it at their angles. */
#ifndef ORBIT_RING_H
#define ORBIT_RING_H

#include "sdk.h"

/* the ring's work: 0x40 bytes, after the task header (orbit_ring_create) */
typedef struct OrbitRing {
    Uint8 state;                    /* +0x00: 0 turns in, 1 goes to the end, 2 waits, 3 climbs, 4 drops (orbit_ring_update) */
    Uint8 mode;                     /* +0x01: 0 the ring stays still (drops once the stage is far on); else it turns */
    Uint16 timer;                   /* +0x02: frames in states 1 and 2 */
    Sint32 turn;                    /* +0x04: the turn angle (njCos's), up by 0x120 or 0x140 a frame */
    NJS_POINT3 pos;                 /* +0x08: where the ring is (the spokes' centre) */
    Float height;                   /* +0x14: the radius the spokes turn at (25 at creation) */
    Float climb;                    /* +0x18: the speed at which height goes up in state 3 */
    Sint32 phase;                   /* +0x1C: the angle the spokes turn from: rand16 at creation, up by speed a frame */
    Sint32 speed;                   /* +0x20: the step of phase: 0x80 at creation, up to 0x200 */
    NJS_POINT3 start;               /* +0x24: where the ring starts */
    NJS_POINT3 end;                 /* +0x30: where it goes to */
    Float drop;                     /* +0x3C: the fall speed in state 4 */
} OrbitRing;

/* a spoke's work: 0x0C bytes, after its object's place (orbit_ring_spoke_make) */
typedef struct OrbitSpoke {
    Uint8 state;                    /* +0x00 */
    Uint8 slot;                     /* +0x01: the spoke's index in the ring, times 16 */
    Uint8 unk_02[2];
    OrbitRing *ring;                /* +0x04: the ring it turns round */
    Sint32 angle;                   /* +0x08: its angle round the ring (0x1555 apart) */
} OrbitSpoke;

/* a spoke: an object from FUN_8c09419c (its update at +0x74, its work at +0x78) */
typedef struct OrbitPart {
    Uint8 unk_00[4];
    NJS_POINT3 pos;                 /* +0x04: where the spoke is */
    NJS_POINT3 delta;               /* +0x10: how far it moved since the last frame */
    Uint8 unk_1C[0x74 - 0x1C];
    Sint32 (*update)(struct OrbitPart *part);   /* +0x74: orbit_ring_spoke_update */
    OrbitSpoke *spoke;              /* +0x78 */
} OrbitPart;

void orbit_ring_update(void *work);
OrbitRing *orbit_ring_create(Float *pts);
void orbit_ring_spoke_make(OrbitRing *o, Sint32 angle, Uint8 which, Uint8 index);
Sint32 orbit_ring_spoke_update(OrbitPart *part);
void orbit_ring_spoke_place(OrbitPart *part);

#endif
