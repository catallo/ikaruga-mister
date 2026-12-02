/* ship_fx.h: the effects that go with a ship (match/src/ship_fx.c): a glow that drifts off to one side of it
   (list 4), a charge that gathers at it (list 2) and a ring (list 2). Each is made by its create routine for
   the ship DAT_8c1e7e88[player] and follows the ship's place (its pos, StageShip in script.h). */
#ifndef SHIP_FX_H
#define SHIP_FX_H

#include "sdk.h"

/* a glow: its work 0x20 bytes, list 4 */
typedef struct ShipGlow {
    Uint8 player;                   /* +0x00 the ship */
    Uint8 side;                     /* +0x01 0: drifts to the left (x - 1.75), else to the right */
    Uint8 phase;                    /* +0x02 0: starts (scale 1.85), 1: shrinks to 0.3, 2: fades */
    Uint8 alpha;                    /* +0x03 0xFF; down by 0x20 a frame in phase 2; ends below 0x20 */
    Uint16 frames;                  /* +0x04 */
    Uint8 unk_06[2];
    Float x, y, z;                  /* +0x08: the place (z: the ship's, when made) */
    Uint32 angle;                   /* +0x14: a random angle, picked every other frame */
    Uint32 flags;                   /* +0x18: sprite flags (0x21 << 24 | the ship's colour bits) */
    Float scale;                    /* +0x1C */
} ShipGlow;

/* a charge: its work 0x18 bytes, list 2 */
typedef struct ShipCharge {
    Uint8 player;                   /* +0x00 */
    Uint8 state;                    /* +0x01 0: gathering, 1: going on (after the ship's flag 0x20 is set) */
    Uint8 flag;                     /* +0x02 set when the ship's flag 0x20 is clear */
    Uint8 alpha;                    /* +0x03 up by 10 a frame to 100 (down by 12 in state 1) */
    Float x, y, z;                  /* +0x04: the ship's place (y 0.5 below) */
    Sint32 phase;                   /* +0x10: up by 0x200 a frame (0x300 in state 1) */
    Uint32 flags;                   /* +0x14 */
} ShipCharge;

/* a ring: its work 0x18 bytes, list 2 */
typedef struct ShipRing {
    Uint8 player;                   /* +0x00 */
    Uint8 unk_01[3];
    Float x, y, z;                  /* +0x04: the ship's place (y 0.5 below, z 0.001 in front) */
    Sint32 phase;                   /* +0x10: up by 0x200 a frame until 0x4000 */
    Uint32 flags;                   /* +0x14 */
} ShipRing;

void glow_update(void *work);
void glow_draw(void *work);
void glow_create(Sint32 player, Sint32 side);
void charge_update(void *work);
void charge_draw(void *work);
void charge_create(Sint32 player);
void ring_update(void *work);
void ring_draw(void *work);
void ring_create(Sint32 player);

#endif
