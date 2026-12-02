/* boss_wheel.h: the wheel of the boss core (boss_core.h): a task (0x7BC bytes, list 1, made by FUN_8c0bb3ec with draw
   boss_wheel_draw; its update FUN_8c0ba398) that turns round the core, with its five arms (each with a flag and a radius,
   fired from the arms' points by boss_wheel_burst) and its hit object, which boss_hit.c's task follows. Only the fields
   of the routines of match/src/boss_wheel.c and boss_hit.c are named here. */
#ifndef BOSS_WHEEL_H
#define BOSS_WHEEL_H

#include "sdk.h"
#include "collide.h"
#include "boss_core.h"


/* the wheel's work, with its task header before it */
typedef struct BossWheel {
    BossCore *core;                 /* +0x00: the core it turns round (its matrix at +0xB4, its angle at +0x20) */
    Uint8 pad_04[6];
    Uint8 hit_on;                   /* +0x0A: set to 1 at the wheel's first state; boss_hit_update ends the hit when 0 */
    Uint8 state;                    /* +0x0B: the wheel's state (boss_wheel_steps) */
    Uint8 count;                    /* +0x0C: a counter of the state's steps (its low nibble shows each 16th) */
    Uint8 pad_0d[5];
    Uint16 timer;                   /* +0x12: frames in the state */
    Uint8 pad_14[4];
    Sint32 turn;                    /* +0x18: the wheel's turn (njRotateY, plus 0x800 for the core's matrix) */
    Uint8 pad_1c[4];
    Sint32 angle;                   /* +0x20: the wheel's angle (njRotateZ of an arm: plus arm * 0x3333) */
    Uint8 pad_24[4];
    Uint16 wait;                    /* +0x28: the wheel's own counter (set to 0 and counted by the update) */
    Uint8 pad_2a[2];
    NJS_POINT3 pos;                 /* +0x2C: its place: point_to_field of the core, in the view */
    HitObj hit;                     /* +0x38: the hit object boss_hit_draw puts in side 3 */
    NJS_POINT3 pts[16];             /* +0x78: the ring's 16 points (boss_wheel_draw: point_to_field of (0, 10, 12), z 1.0004) */
    Uint8 pad_138[0x4C];
    Uint8 lit[5];                   /* +0x184: an arm's flag: 96C4 clears it when the arm's burst is made */
    Uint8 pad_189[3];
    Float rad[5];                   /* +0x18C: the arms' radii (grow to 16 by the update) */
    Float ang[5];                   /* +0x1A0: the arms' angles (the x turn) */
    Uint8 pad_1b4[0x3C];
    Float yoff[5];                  /* +0x1F0: the arms' offsets (96C4 reads the one for its arm) */
    Uint8 pad_204[4];
    ModelNode *nodes[5];            /* +0x208: each arm's model nodes (boss_wheel_draw draws the arm with them) */
    Uint8 pad_21c[0x195];
    Uint8 mat_on;                   /* +0x3B1: nonzero: the draw gets each point's matrix (njGetMatrix) */
    Uint8 pad_3b2[0xA];
    Float mat[16][16];              /* +0x3BC: each of the 16 points' matrix (njGetMatrix in boss_wheel_draw) */
} BossWheel;

/* the shot makers the wheel's states call (not named yet) */
extern void FUN_8c0bbf74(Sint32 kind, BossWheel *w, Sint32 angle, Sint32 extra, Float y);   /* 8C0BBF74 */
extern void FUN_8c0bc138(Sint32 kind, Sint32 flag, BossWheel *w, Sint32 angle, Sint32 extra, Float y); /* 8C0BC138 */

void boss_hit_make(BossWheel *w);                       /* 8C0B93EC */
void boss_hit_update(void *work);                       /* 8C0B93B8 */
void boss_hit_draw(void *work);                         /* 8C0B935C */
void boss_wheel_draw(BossWheel *w);                     /* 8C0B9418: the wheel's draw (its task's draw) */
void boss_wheel_burst(BossWheel *w, Sint32 arm);        /* 8C0B96C4 */
void boss_wheel_steps(BossWheel *w);                    /* 8C0B9D30: the wheel's state machine (its six states) */

#endif
