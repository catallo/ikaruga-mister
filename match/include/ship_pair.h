/* ship_pair.h: the pair of ships' opening (match/src/ship_pair.c): a task on list 2 (work 0x15C, with the header
   before it), made by FUN_8c0b72b0 (8C0B72B0); its update FUN_8c0b6d64 and its draw FUN_8c0b622c (not named yet) run
   its states. Each ship i (its colour in side[i], -1 when it is off) has its place, angles, a start and a goal, a
   velocity, two flares (flare_create at its matrix) and a charge wave and a burst wave (their places are its point
   on the path). The routines here are the parts the update calls for each ship. */
#ifndef SHIP_PAIR_H
#define SHIP_PAIR_H

#include "sdk.h"
#include "flare_fx.h"
#include "wave_fx.h"

typedef struct ShipPair {
    Uint8 state;                    /* +0x00: the update's switch (0 to 4) */
    Sint8 side[2];                  /* +0x01: each ship's colour (0 or 1); -1 when the ship is off */
    Uint8 burst[2];                 /* +0x03: 1 once ship i's burst is made (ship_pair_frame) */
    Uint8 unk_05;
    Sint16 frame;                   /* +0x06: frames the update has run */
    Float pos[2][3];                /* +0x08: each ship's place (copied from the ship: ship_pair_start, ship_pair_follow) */
    Sint32 rot[2][3];               /* +0x20: each ship's angles (x: the ship's, plus 0x4000) */
    Sint32 count;                   /* +0x38: the rise: up 1 a frame to 0xC0 in state 2; added to each ship's start angle about x */
    Float start[2][3];              /* +0x3C: the place each ship starts from */
    Float goal[2][3];               /* +0x54: the place each ship goes to */
    Sint32 start_rot[2][3];         /* +0x6C: the angles each ship starts from */
    Sint32 vel[2][3];               /* +0x84: each ship's velocity (16.16) */
    Sint32 time;                    /* +0x9C: the pair's time: +0x80 a frame in state 1, +0x100 in state 3 */
    Uint8 unk_a0[8];
    NJS_POINT3 pt[2];               /* +0xA8: each ship's point on the path (ship_pair_point): the flares' and waves' place */
    Float rate;                     /* +0xC0: the rate of the rise (state 2): up 0.005 a frame to 0.5 */
    Float matrix[2][16];            /* +0xC4: each ship's matrix (its flares' place: ship_pair_flares) */
    Flare *flare_a[2];              /* +0x144: each ship's first flare (flare_create) */
    Flare *flare_b[2];              /* +0x14C: each ship's second flare */
    Wave *wave[2];                  /* +0x154: each ship's charge wave (ship_pair_frame), ended in its burst */
} ShipPair;

void ship_pair_flares(Uint32 i, ShipPair *w);       /* 8C0B6578: ship i's two flares at its matrix (when on) */
void ship_pair_start(Uint32 i, ShipPair *w);        /* 8C0B65FC: ship i's start from the ship (its flag 4 set) */
void ship_pair_follow(Uint32 i, ShipPair *w);       /* 8C0B67DC: ship i's start follows the ship while it moves */
void ship_pair_return(Uint32 i, ShipPair *w);       /* 8C0B6858: ship i's start is its place; goal and velocity from the colour's table */
void ship_pair_frame(Uint32 i, ShipPair *w);        /* 8C0B69BC: ship i's flares, charge wave and burst at the frames */
void ship_pair_launch(Uint32 i, ShipPair *w);       /* 8C0B6B48: ship i's goal (10 or -10 on x, -20 on y) and velocity */
void ship_pair_point(Uint32 i, ShipPair *w);        /* 8C0B6C38: ship i's point on the stage's path (njCalcPointEx) */

#endif
