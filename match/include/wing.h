/* wing.h: the wings (match/src/wing.c): one wing for each ship, drawn by the task wing_draw (8C0A0124) and turned
   by the task's update (8C0A0BA0, another file). The task's work is 0x150 bytes, list 2, with the header before it;
   it is made by 8C0A10D0 (the stage 1 script's call at position 2125). */
#ifndef WING_H
#define WING_H

#include "sdk.h"
#include "player.h"
#include "wave_fx.h"
#include "flare_fx.h"

/* the wings' work: two wings, wing i is for ship i; each has a place, its angles, the place and angles it starts
   from and the ones it goes to */
typedef struct Wing {
    Uint8 state;                    /* +0x00: the update's state (8C0A0BA0) */
    Sint8 side[2];                  /* +0x01: each wing's colour, 0 or 1; -1 for none (the wing is off) */
    Uint8 unk_03;
    Sint16 frame;                   /* +0x04: the frames the update has run */
    Uint8 unk_06[2];
    NJS_POINT3 pos[2];              /* +0x08: each wing's place */
    Sint32 rot[2][3];               /* +0x20: each wing's angles (x, y, z) */
    NJS_POINT3 start[2];            /* +0x38: the place it starts from (the ship's place while it follows) */
    NJS_POINT3 goal[2];             /* +0x50: the place it goes to */
    Sint32 start_rot[2][3];         /* +0x68: the angles it starts from */
    Sint32 goal_rot[2][3];          /* +0x80: the angles it goes to */
    Sint32 progress;                /* +0x98: the swing's angle: 0 to 0x8000, then the place and angles are the goal's */
    NJS_POINT3 pt[2];               /* +0x9C: each wing's point (njCalcPointEx), the waves' place */
    Float drift;                    /* +0xB4: added to the goal's y (and each wing's y) a frame */
    Float matrix[2][16];            /* +0xB8: each wing's matrix (njGetMatrix) */
    Flare *flare_a[2];              /* +0x138: each wing's first flare (flare_create) */
    Flare *flare_b[2];              /* +0x140: each wing's second flare */
    Wave *wave[2];                  /* +0x148: each wing's wave (made in wing_fly, ended in its burst) */
} Wing;

void wing_draw_one(Sint32 i, Wing *w);                      /* 8C0A003C: wing i's model, when it is on */
void wing_draw(Wing *w);                                    /* 8C0A0124: the task's draw: both wings */
void wing_place(Uint32 i, Wing *w);                         /* 8C0A0144: wing i's place and angles by the progress */
Sint32 wing_place_all(Wing *w);                             /* 8C0A02C4: both wings' places; 1 when the swing is done */
Wave *wing_wave_a(Uint32 colour, Float *pos, Sint32 *rot);  /* 8C0A02F4: the wave of the charge (returned) */
void wing_wave_b(Uint32 colour, Float *pos, Sint32 *rot);   /* 8C0A03A4: the wave of the burst */
void wing_setup(Uint32 i, Wing *w);                         /* 8C0A0468: wing i's flares, start and goal */
void wing_follow(Uint32 i, Wing *w);                        /* 8C0A069C: the start follows the ship while it moves */
void wing_stow(Uint32 i, Wing *w);                          /* 8C0A0718: the wing goes back to the ship (flares on) */
void wing_fly(Uint32 i, Wing *w);                           /* 8C0A088C: the wing's turn, its waves and burst */
void wing_spread(Uint32 i, Wing *w);                        /* 8C0A0A54: the wing spreads out; at frame 60 its goal */
void wing_update(Wing *w);                                   /* 8C0A0BA0: the task update: its states 0 to 6 */

#endif
