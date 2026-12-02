/* stage4_part.h: stage 4's part, its update (match/src/stage4_part.c). Stage4PartWork is the whole 0x380-byte work
   as the update reads it (stage4_set.h's Stage4Part has the draw's view of it): the update is cast to it. */
#ifndef STAGE4_PART_H
#define STAGE4_PART_H

#include "sdk.h"
#include "stage4_set.h"

typedef struct Stage4PartWork {
    NJS_VECTOR pos;                 /* +0x00: its place */
    Sint32 tilt_x;                  /* +0x0C: an angle (kept in save[3] at the start of a move) */
    Sint32 turn;                    /* +0x10: its turn about Y */
    Sint32 tilt_z;                  /* +0x14: an angle (kept in save[5]) */
    Float unk_18;                   /* +0x18: 0 at state 6 */
    Uint8 state;                    /* +0x1C: the update's state, 0 to 20 */
    Uint8 unk_1d;
    Uint16 count;                   /* +0x1E: a frame counter of a state */
    Sint32 phase;                   /* +0x20: the move's angle, 0 to 0x8000 (or 0x10000) */
    Uint8 timer_start;              /* +0x24: boss_timer_create's start */
    Uint8 timer_end;                /* +0x25: its end: set when the time is out */
    Uint8 flag_26;                  /* +0x26 */
    Uint8 flag_27;                  /* +0x27: the game's players are held? (1 from state 13 to the blast) */
    Uint8 shot_kind;                /* +0x28: 4, 2 or 0 by the stage's setting */
    Uint8 mflags;                   /* +0x29: motion_step's flags */
    Uint8 motion;                   /* +0x2A: its motion number */
    Uint8 drawn;                    /* +0x2B: motion_step's result */
    Uint8 started;                  /* +0x2C: stage4_part_init has been called */
    Uint8 area_on;                  /* +0x2D */
    Uint8 area_hit;                 /* +0x2E */
    Uint8 mode;                     /* +0x2F: the guns' mode (stage4_gun) */
    Uint8 flag_30;                  /* +0x30: the part is ending (1) */
    Uint8 flag_31;                  /* +0x31 */
    Uint8 unk_32[2];
    Float frame;                    /* +0x34: the frame of its motion */
    ModelNode *nodes;               /* +0x38 */
    Uint8 guns_left;                /* +0x3C: 2 at the start; the guns still alive */
    Uint8 draw_a;                   /* +0x3D */
    Uint8 draw_b;                   /* +0x3E */
    Uint8 pods_left;                /* +0x3F: 4 at the start; the pods still alive */
    Sint8 port;                     /* +0x40: a sound port (snd_shot_play), -1 none */
    Uint8 step_41;                  /* +0x41 */
    Uint8 arms_made;                /* +0x42: the arms made (0 to 0x36) */
    Uint8 unk_43;
    Float reach_a;                  /* +0x44: 5 each frame (the arms' length range) */
    Float reach_b;                  /* +0x48: 49 */
    Uint16 mask;                    /* +0x4C: the turn's rate steps when count & mask is 0 */
    Uint8 unk_4e[2];
    Sint32 limit;                   /* +0x50: the turn's rate limit */
    Sint32 rate;                    /* +0x54: the turn's rate */
    Uint8 slow;                     /* +0x58: 0 turning up, 1 turning down */
    Uint8 unk_59[3];
    Float save[6];                  /* +0x5C: place and angles as a move starts: x y z, tilt_x, turn - 16, tilt_z */
    Stage4Matrix mat_74;            /* +0x74 */
    Uint8 unk_b4[0x2C0];
    Float open_old;                 /* +0x374: the lift kept before a drop */
    Float open_a;                   /* +0x378 */
    Float open_b;                   /* +0x37C */
} Stage4PartWork;

void stage4_part_update(Stage4Part *p);                 /* 8C0B8554 */

#endif
