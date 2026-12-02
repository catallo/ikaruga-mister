/* ship_pull.h: the pair of ships pulled out of their places (match/src/ship_pull.c): a task on list 2 (work 0x150, with the
   header before it), made by pull_make (8C0C174C); its update is pull_update (8C0C1340) and its draw FUN_8c0c0964 (not named yet).
   The routines here are the parts its states call for each side k (0 or 1); the routines that run the states (FUN_8c0c0ca8,
   FUN_8c0c1b18: not named yet) are not written here. Each side has a colour in side[k] (-1 when the ship is off), its place pt[k] (the wave's place), its place
   and angles copied from the ship, a goal and a velocity from the tables, and two flares (flare_fx.h) and a wave
   (wave_fx.h) of its own. */
#ifndef SHIP_PULL_H
#define SHIP_PULL_H

#include "sdk.h"
#include "flare_fx.h"
#include "wave_fx.h"

/* the pair's work, 0x150 bytes, a task on list 2 (pull_make); the header is before it */
typedef struct PullWork {
    Uint8 state;                    /* +0x00: the update's switch (0 to 4) */
    Sint8 side[2];                  /* +0x01: each ship's colour (0 or 1); -1 when the ship is off */
    Uint8 unk_03;
    Sint16 frame;                   /* +0x04: frames the update has run */
    Uint8 unk_06[2];
    Float pos[2][3];                /* +0x08: each ship's place (copied from the ship's place: pull_start) */
    Sint32 rot[2][3];               /* +0x20: each ship's angles (pull_start: the ship's, plus 0x4000 on x) */
    Float cur[2][3];                /* +0x38: the place it moves from (copied from pos: pull_fly, pull_out_*) */
    Float goal[2][3];               /* +0x50: the place it goes to */
    Sint32 cur_rot[2][3];           /* +0x68: the angles it moves with (copied from rot) */
    Sint32 vel[2][3];               /* +0x80: each ship's velocity (16.16) */
    Sint32 time;                    /* +0x98: the pair's time (the update adds 0x80 a frame in states 1 and 2, 0x90 in 3); the
                                       routines here read it through the update's test only: pull_follow and the rest do not */
    NJS_POINT3 pt[2];               /* +0x9C: each ship's point on the path (the wave's place, pull_event) */
    Float rate;                     /* +0xB4: the rate of state 2: up by 0.005 a frame */
    Uint8 unk_b8[0x80];             /* +0xB8 .. +0x137 */
    Flare *flare_a[2];              /* +0x138: each ship's first flare (flare_create); its state goes up in pull_fly */
    Flare *flare_b[2];              /* +0x140: each ship's second flare */
    Wave *wave[2];                  /* +0x148: each ship's wave (pull_event makes it, ends it) */
} PullWork;

/* the tables the routines copy from (data of ship_pull.c) */
extern Float pull_fly_goal[6];      /* 8C0F6D04: the goal by side (3 floats each) */
extern Sint32 pull_fly_vel[6];      /* 8C0F6D1C: the velocity by side */
extern Float pull_start_goal[6];    /* 8C0F6D40: the goal by ship k */
extern Sint32 pull_start_vel[6];    /* 8C0F6D58: the velocity by ship k */

void pull_update(void *work);               /* 8C0C1340: the pair's update: its five states */
void pull_follow(Uint32 k, PullWork *w);    /* 8C0C0F08: ship k's place copied to cur while its move speed runs; the speed down */
void pull_fly(Uint32 k, PullWork *w);       /* 8C0C0F84: ship k (when on) flies: cur from pos, goal and velocity by side, flares */
void pull_event(Uint32 k, PullWork *w);     /* 8C0C1128: ship k's wave is made at frame 8 (0) or 38 (1), ended at 40 or 62 */
void pull_out_a(Uint32 k, PullWork *w);     /* 8C0C1250: ship k (when on) leaves: goal (+-10, -20, 0), velocity by side */
void pull_out_b(Uint32 k, PullWork *w);     /* 8C0C1A24: ship k (when on) leaves: goal (+-16.5, -20, 0), velocity by k */
void pull_start(Uint32 k, PullWork *w);     /* 8C0C1884: ship k (when on) starts from the ship; the ship is not drawn */
void pull_make(void);                       /* 8C0C174C: makes the pair's task (list 2, work 0x150) and the stage's flags */

#endif
