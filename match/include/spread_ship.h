/* spread_ship.h: the pair of ship copies of the spread (match/src/spread_ship.c): a task (list 2, work 0x150, its
   draw spread_ship_draw) that draws each ship's model, at its own place and angles, blended from the start to the
   target over the time (0 to 0x8000; at 0x8000 and above it is at the target) */
#ifndef SPREAD_SHIP_H
#define SPREAD_SHIP_H

#include "sdk.h"
#include "flare_fx.h"

/* the spread's work (0x150 bytes); i is the ship, 0 or 1 */
typedef struct SpreadShip {
    Uint8 unk_00;
    Sint8 on[2];                    /* +0x01: per ship: negative (bit 7) when its part is off (not drawn, not blended) */
    Uint8 unk_03[5];
    NJS_POINT3 pos[2];              /* +0x08: each ship's place (blended, or the target) */
    Sint32 ang[2][3];               /* +0x20: its angles x, y, z (blended, or the target's) */
    NJS_POINT3 start[2];            /* +0x38: its start place */
    NJS_POINT3 target[2];           /* +0x50: its target place */
    Sint32 start_ang[2][3];         /* +0x68: its start angles */
    Sint32 target_ang[2][3];        /* +0x80: its target angles */
    Sint32 time;                    /* +0x98: the time: below 0x8000 it blends; at 0x8000 and above it is at the target */
    Uint8 unk_9c[0xB8 - 0x9C];
    Float mat[2][16];               /* +0xB8: each ship's matrix (njGetMatrix, 0x40 bytes) */
    Flare *flare_a[2];              /* +0x138: each ship's first flare (flare_create, by the setup) */
    Flare *flare_b[2];              /* +0x140: each ship's second flare */
    Uint8 unk_148[0x150 - 0x148];
} SpreadShip;

void spread_ship_part_draw(Uint32 i, SpreadShip *w);   /* 8C0C087C: ship i's model at its place and angles, if it is on and in view */
void spread_ship_draw(SpreadShip *w);                  /* 8C0C0964: the task's draw: both ships */
void spread_ship_blend(Uint32 i, SpreadShip *w);       /* 8C0C0984: ship i's place and angles blended (or at the target) */
Sint32 spread_ship_step(SpreadShip *w);                /* 8C0C0B04: both blended; returns whether the time is at its end */
void spread_ship_setup(Uint32 i, SpreadShip *w);       /* 8C0C0CA8: ship i's flares, place and angles from the ship and the tables, when on */

#endif
