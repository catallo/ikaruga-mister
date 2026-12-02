/* hold_side.h: the holding thing's work and the routines of its two sides (match/src/hold_side.c). The holding thing is a
   task on list 2 (work 0x290 bytes, the header before it), made by hold_make (8C0CE4FC) with the update hold_update
   (hold_update.c) and the draw hold_draw (8C0CD488, hold.c). Each side (0 and 1) is one ship held by it: the ship's place is
   its start while the ship moves, it goes to a goal by its colour, and it makes a wave and two flares as it goes. The
   work is laid out as the wing's (wing.h) up to +0x98; the waves' places and the side flags come after. */
#ifndef HOLD_SIDE_H
#define HOLD_SIDE_H

#include "sdk.h"
#include "flare_fx.h"
#include "wave_fx.h"

/* the holding thing's work: per side (index 0 and 1) a place, angles, the place and angles it moves from, its goal, the
   goal's angles, and its flares and wave */
typedef struct HoldWork {
    Uint8 state;                    /* +0x00: the update's switch (0 to 5) */
    Sint8 side[2];                  /* +0x01: each side's colour (0 or 1); -1 when the ship is not held */
    Uint8 unk_03[3];
    Uint16 frame;                   /* +0x06: frames the update has run */
    NJS_POINT3 pos[2];              /* +0x08: each side's place (the ship's place when it is taken) */
    Sint32 rot[2][3];               /* +0x20: each side's angles */
    NJS_POINT3 start[2];            /* +0x38: the place it moves from */
    NJS_POINT3 goal[2];             /* +0x50: the place it goes to (floats, by colour: hold_stow) */
    Sint32 start_rot[2][3];         /* +0x68: the angles it moves from */
    Sint32 goal_rot[2][3];          /* +0x80: the angles it goes to */
    Sint32 progress;                /* +0x98: the holding thing's progress (0x7FFF and past: arrived) */
    Uint8 unk_9c[4];                /* +0x9C */
    NJS_POINT3 pt[2];               /* +0xA0: each side's point (the place of its wave) */
    Float matrix[2][16];            /* +0xB8: each side's matrix */
    Flare *flare_a[2];              /* +0x138: each side's first flare (flare_create) */
    Flare *flare_b[2];              /* +0x140: each side's second flare */
    Wave *wave[2];                  /* +0x148: each side's wave (made at its frame 8 or 38, ended at 40 or 62) */
    Uint8 burst[2];                 /* +0x150: 1 once a side's burst is made (hold_wave_step), its goal's z then turns */
    Uint8 unk_152[0x290 - 0x152];
} HoldWork;

/* the tables the routines copy from (data of hold_side.c) */
extern Float hold_goal_tab[6];      /* 8C11475C: the stow's goal by colour (3 floats each) */
extern Sint32 hold_goal_rot_tab[6]; /* 8C114774: the stow's goal angles by colour */

void hold_follow(Uint32 k, HoldWork *w);        /* 8C0CDA34: side k's start is its ship's place while the ship moves */
void hold_stow(Uint32 k, HoldWork *w);          /* 8C0CDAB0: side k goes back: start from its place, goal by colour */
void hold_wave_step(Uint32 k, HoldWork *w);     /* 8C0CDC54: side k: its flash at frame 8 (38 for side 1), its fade and burst at 32 (62) */
void hold_release(Uint32 k, HoldWork *w);       /* 8C0CDD90: side k is let go: start from its place, goal (+-10, -25, 0) */
void hold_make(void);                           /* 8C0CE4FC: makes the holding thing's task (list 2, work 0x290) and the stage's flags */

#endif
