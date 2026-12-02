/* wing_pair.h: the pair of wings of the two ships (match/src/wing_pair.c): a task on list 2 (work 0x15C bytes, with the
   header before it), made by a stage script (8C0A6744). Its update (8C0A602C, another file) runs its states; its draw
   is wing_pair_draw (8C0A5748). Each ship has its place, its goal and its velocity; the ships' own places and headings
   are copied into the work, and two flares and two waves come out at each ship's matrix. */
#ifndef WING_PAIR_H
#define WING_PAIR_H

#include "sdk.h"
#include "player.h"
#include "flare_fx.h"
#include "wave_fx.h"

/* the work: all per ship (index 0 and 1), with a 3-float vector or angle triple each */
typedef struct WingPair {
    Uint8 mode;                     /* +0x00: the update's switch (0 to 3); 4 with 6 is the end of the pair */
    Uint8 state;                    /* +0x01: the state (0 start, 1 flying, 2 falling, 3 the speed up, 4: the end); the
                                       draw does nothing at 0 */
    Sint16 frame;                   /* +0x02: frames the update has run */
    Uint8 unk_04[0x0C];
    Sint8 side[2];                  /* +0x10: each ship's colour (0 or 1) for the pair; -1 for none */
    Uint8 unk_12[2];
    Float place[2][3];              /* +0x14: each ship's place at the start (the place it moves from) */
    Float goal[2][3];               /* +0x2C: each ship's goal place, from the table by its colour (wing_pair_start) */
    Sint32 ang[2][3];               /* +0x44: each ship's angles from the start */
    Sint32 vel[2][3];               /* +0x5C: each ship's velocity (x and y 0; z from the table by its colour, 16.16) */
    Sint32 acc;                     /* +0x74: a running count: +0xC0 a frame in state 1, +0x58 in state 3 */
    Float ship_pos[2][3];           /* +0x78: each ship's place (copied from the ship, 602c state 0) */
    Sint32 ship_ang[2][3];          /* +0x90: each ship's angles: x (ship +0x84), y (+0x88), heading (+0x8C) */
    Float speed;                    /* +0xA8: the speed the pair flies at: 0 up by 0.1 a frame to 2 */
    Flare *flare_a[2];              /* +0xAC: each ship's first flare (flare_create) */
    Flare *flare_b[2];              /* +0xB4: each ship's second flare */
    Wave *wave[2];                  /* +0xBC: each ship's wave (wave_pair_a's charge, ended in the burst) */
    Float wave_pos[2][3];           /* +0xC4: the place of each ship's wave */
    Float matrix[2][16];            /* +0xDC: each ship's matrix (njGetMatrix), drawn with its model */
} WingPair;

void wing_pair_draw(WingPair *w);                       /* 8C0A5748: the task's draw: each ship's matrix and model */
Wave *wing_pair_wave_a(Uint32 colour, Float *pos, Sint32 *rot); /* 8C0A58E4: the charge wave (returned) */
void wing_pair_wave_b(Uint32 colour, Float *pos, Sint32 *rot); /* 8C0A5994: the burst wave */
void wing_pair_ship_apply(Uint32 i, WingPair *w);       /* 8C0A5A58: the ship i takes the pair's place and angles */
void wing_pair_frame(Uint32 i, WingPair *w);            /* 8C0A5B18: ship i's frame: flare and wave timing, sound 0x10C */
void wing_pair_start(Uint32 i, WingPair *w);            /* 8C0A5CD0: ship i's start: place, angles, goal, velocity */
void wing_pair_follow(Uint32 i, WingPair *w);           /* 8C0A5DE4: ship i follows its ship (speed falls), flares */

#endif
